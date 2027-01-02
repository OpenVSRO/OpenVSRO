#include "DDJPayloadCache.h"
#include <functional>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <utility>

CDDJPayloadCache::Entry::Entry()
    : pData(NULL), size(0), committed(0)
{
}

CDDJPayloadCache::Entry::~Entry()
{
    free(pData);
}

CDDJPayloadCache::Entry::Entry(Entry&& other) noexcept
    : pData(other.pData), size(other.size), committed(other.committed), lru(other.lru)
{
    other.pData = NULL;
    other.size = 0;
    other.committed = 0;
}

bool CDDJPayloadCache::KeyLess::operator()(const Key& a, const Key& b) const
{
    if (a.pFM != b.pFM)
        return std::less<IFileManager*>()(a.pFM, b.pFM);
    if (a.offset != b.offset)
        return a.offset < b.offset;
    return a.path < b.path;
}

CDDJPayloadCache::CDDJPayloadCache(size_t nBudgetBytes, size_t nMaxEntryBytes)
    : m_budgetBytes(nBudgetBytes), m_maxEntryBytes(nMaxEntryBytes), m_committedBytes(0),
      m_hits(0), m_misses(0), m_inserts(0), m_evictions(0), m_rejected(0)
{
    InitializeCriticalSection(&m_cs);
}

CDDJPayloadCache::~CDDJPayloadCache()
{
    m_entries.clear();
    m_lru.clear();
    DeleteCriticalSection(&m_cs);
}

void CDDJPayloadCache::Lock() const
{
    EnterCriticalSection(&m_cs);
}

void CDDJPayloadCache::Unlock() const
{
    LeaveCriticalSection(&m_cs);
}

void CDDJPayloadCache::EvictToFit(size_t nIncomingBytes)
{
    while (!m_lru.empty()
           && (nIncomingBytes > m_budgetBytes
               || m_committedBytes > m_budgetBytes - nIncomingBytes))
    {
        const Key& victimKey = m_lru.back();
        EntryMap::iterator victim = m_entries.find(victimKey);
        if (victim != m_entries.end())
        {
            m_committedBytes -= victim->second.committed;
            m_entries.erase(victim);
        }
        m_lru.pop_back();
        ++m_evictions;
    }
}

bool CDDJPayloadCache::Copy(IFileManager* pFM, const char* pszPath, DWORD dwOffset,
                            void* pOut, size_t nCapacity, size_t* pnSize)
{
    if (pnSize)
        *pnSize = 0;

    if (!pFM || !pszPath || !pOut || nCapacity == 0)
    {
        Lock();
        ++m_misses;
        Unlock();
        return false;
    }

    Key key;
    try
    {
        key.pFM = pFM;
        key.path.assign(pszPath);
        key.offset = dwOffset;
    }
    catch (...)
    {
        Lock();
        ++m_misses;
        Unlock();
        return false;
    }

    Lock();
    EntryMap::iterator it = m_entries.find(key);
    if (it == m_entries.end())
    {
        ++m_misses;
        Unlock();
        return false;
    }
    const size_t nSize = it->second.size;
    if (nSize > nCapacity)
    {
        ++m_misses;
        Unlock();
        return false;
    }
    memcpy(pOut, it->second.pData, nSize);
    m_lru.splice(m_lru.begin(), m_lru, it->second.lru);
    ++m_hits;
    if (pnSize)
        *pnSize = nSize;
    Unlock();
    return true;
}

void CDDJPayloadCache::Insert(IFileManager* pFM, const char* pszPath, DWORD dwOffset,
                              const void* pData, size_t nSize)
{
    if (!pFM || !pszPath || !pData || nSize == 0)
    {
        Lock();
        ++m_rejected;
        Unlock();
        return;
    }

    Key key;
    try
    {
        key.pFM = pFM;
        key.path.assign(pszPath);
        key.offset = dwOffset;
    }
    catch (...)
    {
        Lock();
        ++m_rejected;
        Unlock();
        return;
    }

    // Reject obvious oversize before allocating a private copy.
    Lock();
    if (nSize > m_maxEntryBytes || nSize > m_budgetBytes)
    {
        ++m_rejected;
        Unlock();
        return;
    }
    Unlock();

    Entry entry;
    entry.pData = static_cast<BYTE*>(malloc(nSize));
    if (!entry.pData)
    {
        Lock();
        ++m_rejected;
        Unlock();
        return;
    }
    memcpy(entry.pData, pData, nSize);
    entry.size = nSize;
    entry.committed = _msize(entry.pData);
    if (entry.committed < nSize)
    {
        Lock();
        ++m_rejected;
        Unlock();
        return;
    }

    Lock();
    if (entry.committed > m_budgetBytes)
    {
        ++m_rejected;
        Unlock();
        return;
    }
    const size_t nCommitted = entry.committed;

    EntryMap::iterator existing = m_entries.find(key);
    if (existing != m_entries.end())
    {
        m_committedBytes -= existing->second.committed;
        m_lru.erase(existing->second.lru);
        m_entries.erase(existing);
    }
    EvictToFit(nCommitted);
    if (m_committedBytes > m_budgetBytes - nCommitted)
    {
        ++m_rejected;
        Unlock();
        return;
    }

    bool bPushed = false;
    try
    {
        m_lru.push_front(key);
        bPushed = true;
        entry.lru = m_lru.begin();
        std::pair<EntryMap::iterator, bool> inserted = m_entries.emplace(key, std::move(entry));
        if (!inserted.second)
        {
            m_lru.pop_front();
            ++m_rejected;
            Unlock();
            return;
        }
    }
    catch (...)
    {
        if (bPushed)
            m_lru.pop_front();
        ++m_rejected;
        Unlock();
        return;
    }
    m_committedBytes += nCommitted;
    ++m_inserts;
    Unlock();
}

void CDDJPayloadCache::SetBudgetBytes(size_t nBudgetBytes)
{
    Lock();
    m_budgetBytes = nBudgetBytes;
    EvictToFit(0);
    Unlock();
}

size_t CDDJPayloadCache::BudgetBytes() const
{
    Lock();
    const size_t nBudget = m_budgetBytes;
    Unlock();
    return nBudget;
}

size_t CDDJPayloadCache::MaxEntryBytes() const
{
    Lock();
    const size_t nMax = m_maxEntryBytes;
    Unlock();
    return nMax;
}

CDDJPayloadCache::Stats CDDJPayloadCache::GetStats() const
{
    Lock();
    Stats stats;
    stats.entries = m_entries.size();
    stats.budgetBytes = m_budgetBytes;
    stats.maxEntryBytes = m_maxEntryBytes;
    stats.committedBytes = m_committedBytes;
    stats.hits = m_hits;
    stats.misses = m_misses;
    stats.inserts = m_inserts;
    stats.evictions = m_evictions;
    stats.rejected = m_rejected;
    Unlock();
    return stats;
}

void CDDJPayloadCache::Clear()
{
    Lock();
    m_entries.clear();
    m_lru.clear();
    m_committedBytes = 0;
    m_hits = 0;
    m_misses = 0;
    m_inserts = 0;
    m_evictions = 0;
    m_rejected = 0;
    Unlock();
}

CDDJPayloadCache& GetDDJPayloadCache()
{
    // Deliberately process-lifetime: the loader worker is only joined in
    // CTextureLoadingManager's destructor during static destruction, so the cache must stay valid
    // until then; the OS reclaims it at process exit.
    static CDDJPayloadCache* s_pCache =
        new CDDJPayloadCache(kDDJPayloadCacheBudgetBytes, kDDJPayloadCacheMaxEntryBytes);
    return *s_pCache;
}
