#pragma once

#include <windows.h>
#include <stddef.h>
#include <list>
#include <map>
#include <string>

class IFileManager;

// Bounded CPU cache of compressed DDJ records (the nSize / dwResourceType / DDS bytes read from a
// pack), shared by the main-thread and worker-thread loaders on the dx11 path. A hit returns the
// record without opening or reading the archive. Main-thread loads may then share an immutable
// GPU texture for repeated records (CD3D11Texture); a locked wrapper detaches before writing.
//
// Keys are (file manager, path, offset), where offset is the request's ddj offset (0 for a JMXV
// file opened from the start). Entries are evicted least-recently-used and the budget is accounted
// in committed payload allocation bytes (measured with _msize, not nominal sizes). Records larger
// than the per-entry cap or the budget are not cached.
class CDDJPayloadCache
{
public:
    struct Stats
    {
        size_t entries;
        size_t budgetBytes;
        size_t maxEntryBytes;
        size_t committedBytes;
        unsigned long long hits;
        unsigned long long misses;
        unsigned long long inserts;
        unsigned long long evictions;
        unsigned long long rejected;
    };

    CDDJPayloadCache(size_t nBudgetBytes, size_t nMaxEntryBytes);
    ~CDDJPayloadCache();
    CDDJPayloadCache(const CDDJPayloadCache&) = delete;
    CDDJPayloadCache& operator=(const CDDJPayloadCache&) = delete;

    // Copies the cached record for the key into pOut. Returns false on a miss, invalid input or
    // when the record does not fit nCapacity. On success *pnSize receives the record size.
    bool Copy(IFileManager* pFM, const char* pszPath, DWORD dwOffset,
              void* pOut, size_t nCapacity, size_t* pnSize);

    // Stores a copy of the record under the key, replacing an existing entry if present.
    void Insert(IFileManager* pFM, const char* pszPath, DWORD dwOffset,
                const void* pData, size_t nSize);

    void   SetBudgetBytes(size_t nBudgetBytes);
    size_t BudgetBytes() const;
    size_t MaxEntryBytes() const;
    Stats  GetStats() const;
    void   Clear();

private:
    struct Key
    {
        IFileManager* pFM;
        std::string   path;
        DWORD         offset;
    };

    struct KeyLess
    {
        bool operator()(const Key& a, const Key& b) const;
    };

    // The payload is a malloc block: _msize gives its committed size, whereas the STL's
    // >= 4 KiB aligned interior pointers must not be passed to _msize.
    struct Entry
    {
        BYTE*  pData;
        size_t size;
        size_t committed;
        std::list<Key>::iterator lru;

        Entry();
        ~Entry();
        Entry(Entry&& other) noexcept;
        Entry(const Entry&) = delete;
        Entry& operator=(const Entry&) = delete;
    };

    typedef std::map<Key, Entry, KeyLess> EntryMap;

    void EvictToFit(size_t nIncomingBytes);
    void Lock() const;
    void Unlock() const;

    mutable CRITICAL_SECTION m_cs;
    EntryMap                 m_entries;
    std::list<Key>           m_lru;
    size_t                   m_budgetBytes;
    size_t                   m_maxEntryBytes;
    size_t                   m_committedBytes;
    unsigned long long       m_hits;
    unsigned long long       m_misses;
    unsigned long long       m_inserts;
    unsigned long long       m_evictions;
    unsigned long long       m_rejected;
};

// 128 MiB budget with a 256 KiB per-entry cap: the fixed-route simulation reached 2,039-2,069
// repeat hits (the uncapped 128 MiB LRU reached 768 because one-off large textures evicted them).
static const size_t kDDJPayloadCacheBudgetBytes = 128u * 1024u * 1024u;
static const size_t kDDJPayloadCacheMaxEntryBytes = 256u * 1024u;

// Process-wide cache shared by DDJTexture.cpp and CTextureLoadingManager.cpp.
CDDJPayloadCache& GetDDJPayloadCache();
