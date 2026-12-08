#include "CSoundCache.h"
#include "CGEffSoundBody.h"   // the owner's member-function pointers are called here
#include <utility>            // std::make_pair

// 0xA76400
CSoundCache::CSoundCache()
    : m_pOwner(NULL)
    , m_pfnLoad(NULL)
    , m_pfnRelease(NULL)
    , m_dwMaxEntries(64)
{
}

// 0xA764B0
CSoundCache::~CSoundCache()
{
}

// 0xA6E730
IPrimSound* CSoundCache::Acquire(const LString& strName)
{
    LMap<LString, SSoundCacheEntry>::Type::iterator it = m_map.find(strName);
    if ( it == m_map.end() )
    {
        IPrimSound* pSound = NULL;
        if ( !(m_pOwner->*m_pfnLoad)(strName, &pSound) )
            return NULL;
        SSoundCacheEntry entry;
        entry.dwRefCount = 1;
        entry.pSound = pSound;
        entry.itLru = LList<const LString*>::Type::iterator();   // not parked (the original zeroes it)
        m_map.insert(std::make_pair(strName, entry));
        return pSound;
    }

    SSoundCacheEntry& entry = it->second;
    if ( !entry.dwRefCount )
        m_lru.erase(entry.itLru);   // taken back from the parked list
    ++entry.dwRefCount;
    return entry.pSound;
}

// 0xA6E890. The original asserts (debug iterator checks) when strName is not cached.
int CSoundCache::Release(const LString& strName)
{
    LMap<LString, SSoundCacheEntry>::Type::iterator it = m_map.find(strName);
    SSoundCacheEntry& entry = it->second;
    if ( !m_dwMaxEntries )
    {
        if ( entry.dwRefCount == 1 )
        {
            (m_pOwner->*m_pfnRelease)(entry.pSound);
            m_map.erase(it);
            return 0;
        }
        return --entry.dwRefCount;
    }

    if ( entry.dwRefCount == 1 )
    {
        // Park the entry (its key is the map node's), then release the oldest parked sounds.
        entry.itLru = m_lru.insert(m_lru.end(), &it->first);
        while ( m_lru.size() >= m_dwMaxEntries )
        {
            LMap<LString, SSoundCacheEntry>::Type::iterator itOldest = m_map.find(*m_lru.front());
            (m_pOwner->*m_pfnRelease)(itOldest->second.pSound);
            m_map.erase(itOldest);
            m_lru.pop_front();
        }
    }
    return --entry.dwRefCount;
}

// 0xA6EA10. The original asserts (debug iterator checks) when a parked key is not in the map.
void CSoundCache::PurgeIdle()
{
    while ( !m_lru.empty() )
    {
        LMap<LString, SSoundCacheEntry>::Type::iterator it = m_map.find(*m_lru.front());
        (m_pOwner->*m_pfnRelease)(it->second.pSound);
        m_map.erase(it);
        m_lru.pop_front();
    }
}

// 0xA6E6C0
void CSoundCache::ForEach(PFN_VISIT pfnVisit, LONG lParam)
{
    for ( LMap<LString, SSoundCacheEntry>::Type::iterator it = m_map.begin(); it != m_map.end(); ++it )
        pfnVisit(it->second.pSound, lParam);
}
