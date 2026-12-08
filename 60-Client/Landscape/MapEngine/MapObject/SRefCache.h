#pragma once

// SRefCache<K, V>: the reference-counted resource cache of SWorld (Landscape\MapEngine\Map.cpp; no
// RTTI, the name is ours). Five instances sit in SWorld at +0x238F .. +0x2437 (constructors
// 0xA28990 / 0xA28AB0 / 0xA28BD0, destructors 0xA28A20 / 0xA28B40 / 0xA28C60); the two 44-byte
// ones (SRefCacheEx) make their values from creation arguments instead of loading them.
//
// A key maps to {reference count, value, position in the retired list}. Acquire loads a missing value
// through m_pfnLoad(m_pOwner, key, &value) and counts the reference; Release drops it: with
// m_nMaxRetained 0 the value is released at once (m_pfnRelease(m_pOwner, value)), else the key goes to
// the back of m_listRetired and the oldest retired keys are released while the list holds
// m_nMaxRetained or more. EvictRetired releases every retired key, Clear every key.
//
// The original instantiates every method once per cache (the addresses below); the map, list and
// iterator operations are the inlined std library ones.
//
// Layout from the constructors (the list head 12-byte node, the tree head with its nil flag) and the
// users: the map value is 16 bytes {count, value, list iterator} (tree node 36 bytes for a 2- or
// 4-byte key, 60 for an LString key); the retired list holds pointers to the keys inside the map
// nodes (12-byte list nodes for every key type).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LList / LMap

template <class K, class V>
struct SRefCache
{
    // The owner's loader: TRUE and *pValue set when the value of key could be made. The original
    // callbacks are __thiscall on the owner (SWorld); the rewrite passes the owner explicitly.
    typedef BOOL (*PFN_LOAD)(void* pOwner, const K& key, V* pValue);
    // The owner's release of a value the cache drops.
    typedef void (*PFN_RELEASE)(void* pOwner, V value);
    // The visitor of VisitValues.
    typedef void (*PFN_VISIT)(V value);

    typedef typename LList<const K*>::Type RetiredList;

    // The map value: the reference count, the value and (while the count is 0) the key's place in
    // m_listRetired.
    struct SEntry
    {
        int                             nRefCount;      // +0x00
        V                               value;          // +0x04
        typename RetiredList::iterator  itRetired;      // +0x08
    };
    typedef typename LMap<K, SEntry>::Type EntryMap;

    // 0xA28990 / 0xA28AB0 / 0xA28BD0 (one per instantiation): empty containers, no owner or
    // callbacks; nMaxRetained 0 keeps nothing retired.
    explicit SRefCache(DWORD nMaxRetained)
        : m_pOwner(NULL), m_pfnLoad(NULL), m_pfnRelease(NULL), m_nMaxRetained(nMaxRetained)
    {
    }

    // 0xA19F20 (region) / 0xA1A0E0 (block) / 0xA1A3B0 (resource, LString key): the value of key with
    // one more reference. A missing key is loaded (none, and nothing cached, when the loader fails);
    // a retired key leaves the retired list.
    V Acquire(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        if ( it == m_map.end() )
        {
            V value = V();
            if ( !m_pfnLoad(m_pOwner, key, &value) )
                return V();
            InsertEntry(key, value);
            return value;
        }
        return AddReference(it->second);
    }

    // (Inline in SWorld::CollectVisibleWorldBlocks 0xA2B370: the block neighbours.) The value of a
    // cached key with one more reference (a retired key leaves the retired list); none, and nothing
    // loaded, when the key is not cached.
    V AcquireCached(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        if ( it == m_map.end() )
            return V();
        return AddReference(it->second);
    }

    // 0xA14FE0 (the region cache's copy; FindActiveCachedValue): the value of key while it is
    // referenced, else none. No reference is taken.
    V FindActive(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        if ( it == m_map.end() || it->second.nRefCount == 0 )
            return V();
        return it->second.value;
    }

    // 0x9EF120 (the resource cache's copy for the model instances; index CacheAcquire): Acquire by a
    // narrow name, reporting *pnRefCount (the count after the call; -1 when the loader failed) and
    // *pbWasRetired (1 when a cached key came back from the retired list). For the LString-keyed cache.
    V AcquireByName(const char* pszKey, int* pnRefCount, int* pbWasRetired)
    {
        const K key(pszKey);
        typename EntryMap::iterator it = m_map.find(key);
        if ( it != m_map.end() )
        {
            SEntry& entry = it->second;
            if ( entry.nRefCount )
            {
                *pbWasRetired = 0;
            }
            else
            {
                m_listRetired.erase(entry.itRetired);
                *pbWasRetired = 1;
            }
            *pnRefCount = ++entry.nRefCount;
            return entry.value;
        }
        *pbWasRetired = 0;
        V value = V();
        if ( !m_pfnLoad(m_pOwner, key, &value) )
        {
            *pnRefCount = -1;
            return V();
        }
        InsertEntry(key, value);
        *pnRefCount = 1;
        return value;
    }

    // 0x9EEDF0 (the resource cache's copy; index CacheFind): the cached value of key whatever its
    // reference count; none when the key is not cached. No reference is taken.
    V FindValue(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        if ( it == m_map.end() )
            return V();
        return it->second.value;
    }

    // 0x9EEE50 (the resource cache's copy; index CacheRelease): Release by a narrow name. For the
    // LString-keyed cache.
    int ReleaseByName(const char* pszKey)
    {
        return Release(K(pszKey));
    }

    // 0xA15040 (region) / 0xA15320 (block) / 0xA155B0 (object) / 0xA34D40 (dungeon) / 0xA15950
    // (resource): one reference of the cached key less; the remaining count. The key must be cached
    // (the original's checked iterator asserts otherwise).
    int Release(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        SEntry& entry = it->second;
        if ( !m_nMaxRetained )
        {
            if ( entry.nRefCount == 1 )
            {
                m_pfnRelease(m_pOwner, entry.value);
                m_map.erase(it);
                return 0;
            }
            return --entry.nRefCount;
        }

        if ( entry.nRefCount == 1 )
        {
            // The last reference: the key is retired; the oldest retired keys go while too many are.
            entry.itRetired = m_listRetired.insert(m_listRetired.end(), &it->first);
            while ( m_listRetired.size() >= m_nMaxRetained )
                ReleaseOldestRetired();
        }
        return --entry.nRefCount;
    }

    // 0xA15490 (block) / 0xA15720 (object): Release without retiring: the value is released with its
    // last reference whatever m_nMaxRetained says.
    int ReleaseNow(const K& key)
    {
        typename EntryMap::iterator it = m_map.find(key);
        SEntry& entry = it->second;
        if ( entry.nRefCount == 1 )
        {
            m_pfnRelease(m_pOwner, entry.value);
            m_map.erase(it);
            return 0;
        }
        return --entry.nRefCount;
    }

    // 0xA151B0 (region) / 0xA15510 (block) / 0xA157A0 (object) / 0xA15840 (dungeon) / 0xA15AC0
    // (resource): release every retired key.
    void EvictRetired()
    {
        while ( m_listRetired.size() )
            ReleaseOldestRetired();
    }

    // 0xA19ED0 (region) / 0xA1A010 (block) / 0xA1A2C0 (object) / 0xA1A310 (dungeon) / 0xA1A360
    // (resource): EvictRetired, then every key still referenced is released too.
    void Clear()
    {
        EvictRetired();
        for ( typename EntryMap::iterator it = m_map.begin(); it != m_map.end(); it = m_map.begin() )
        {
            m_pfnRelease(m_pOwner, it->second.value);
            m_map.erase(it);
        }
    }

    // 0xA14F10 (region) / 0xA15250 (block): the references of all cached keys.
    int SumReferences()
    {
        int nSum = 0;
        for ( typename EntryMap::iterator it = m_map.begin(); it != m_map.end(); ++it )
            nSum += it->second.nRefCount;
        return nSum;
    }

    // 0xA14F70 (region) / 0xA152B0 (block) / 0xA158E0 (resource): pfnVisit on every cached value.
    void VisitValues(PFN_VISIT pfnVisit)
    {
        for ( typename EntryMap::iterator it = m_map.begin(); it != m_map.end(); ++it )
            pfnVisit(it->second.value);
    }

    // The number of cached keys (Map.cpp's asserts "m_BlockCache.size()==0" ...).
    size_t size() const
    {
        return m_map.size();
    }

protected:
    // A new key with its first reference (the iterator into m_listRetired unset).
    void InsertEntry(const K& key, V value)
    {
        SEntry entry;
        entry.nRefCount = 1;
        entry.value = value;
        entry.itRetired = typename RetiredList::iterator();
        m_map.insert(typename EntryMap::value_type(key, entry));
    }

    // One more reference of a cached entry; a retired one leaves the retired list.
    V AddReference(SEntry& entry)
    {
        if ( entry.nRefCount == 0 )
            m_listRetired.erase(entry.itRetired);
        ++entry.nRefCount;
        return entry.value;
    }

    // The oldest retired key is released and forgotten.
    void ReleaseOldestRetired()
    {
        typename EntryMap::iterator itOld = m_map.find(*m_listRetired.front());
        m_pfnRelease(m_pOwner, itOld->second.value);
        m_map.erase(itOld);
        m_listRetired.pop_front();
    }

public:
    RetiredList                     m_listRetired;      // +0x00 retired keys (pointers into m_map), oldest first
    EntryMap                        m_map;              // +0x0C key -> entry
    void*                           m_pOwner;           // +0x18 the first argument of the callbacks
    PFN_LOAD                        m_pfnLoad;          // +0x1C
    PFN_RELEASE                     m_pfnRelease;       // +0x20
    DWORD                           m_nMaxRetained;     // +0x24
};
