#include "client/renderer/GfxTypes.h"
#include "CTextureCache.h"
#include "CGame.h"   // the owner's member-function pointers are called here; g_Game
#include <utility>   // std::make_pair

// 0x848AB0
CTextureCache::CTextureCache()
    : m_pOwner(NULL)
    , m_pfnLoad(NULL)
    , m_pfnRelease(NULL)
    , m_dwMaxEntries(256)
{
}

// 0x848B50
CTextureCache::~CTextureCache()
{
}

// 0x841100. The original asserts (debug iterator checks) when a parked key is not in the map.
void CTextureCache::DrainParked()
{
    while ( !m_lru.empty() )
    {
        LMap<LString, STextureCacheEntry>::Type::iterator it = m_map.find(*m_lru.front());
        (m_pOwner->*m_pfnRelease)(it->second.pTexture);
        m_map.erase(it);
        m_lru.pop_front();
    }
}

// 0x500670
GfxTexture* CTextureCache::Acquire(const LString& strName)
{
    LMap<LString, STextureCacheEntry>::Type::iterator it = m_map.find(strName);
    if ( it == m_map.end() )
    {
        GfxTexture* pTexture = NULL;
        if ( !(m_pOwner->*m_pfnLoad)(strName, &pTexture) )
            return NULL;
        STextureCacheEntry entry;
        entry.dwRefCount = 1;
        entry.pTexture = pTexture;
        entry.itLru = LList<const LString*>::Type::iterator();   // not parked (the original zeroes it)
        m_map.insert(std::make_pair(strName, entry));
        return pTexture;
    }

    STextureCacheEntry& entry = it->second;
    if ( !entry.dwRefCount )
        m_lru.erase(entry.itLru);   // taken back from the parked list
    ++entry.dwRefCount;
    return entry.pTexture;
}

// 0x5000D0. The original asserts (debug iterator checks) when strName is not cached.
int CTextureCache::Release(const LString& strName)
{
    LMap<LString, STextureCacheEntry>::Type::iterator it = m_map.find(strName);
    STextureCacheEntry& entry = it->second;
    if ( !m_dwMaxEntries )
    {
        if ( entry.dwRefCount == 1 )
        {
            (m_pOwner->*m_pfnRelease)(entry.pTexture);
            m_map.erase(it);
            return 0;
        }
        return --entry.dwRefCount;
    }

    if ( entry.dwRefCount == 1 )
    {
        // Park the entry (its key is the map node's), then release the oldest parked textures.
        entry.itLru = m_lru.insert(m_lru.end(), &it->first);
        while ( m_lru.size() >= m_dwMaxEntries )
        {
            LMap<LString, STextureCacheEntry>::Type::iterator itOldest = m_map.find(*m_lru.front());
            (m_pOwner->*m_pfnRelease)(itOldest->second.pTexture);
            m_map.erase(itOldest);
            m_lru.pop_front();
        }
    }
    return --entry.dwRefCount;
}

// 0x500250. The original asserts (debug iterator checks) when strName is not cached.
int CTextureCache::ReleaseNow(const LString& strName)
{
    LMap<LString, STextureCacheEntry>::Type::iterator it = m_map.find(strName);
    STextureCacheEntry& entry = it->second;
    if ( entry.dwRefCount == 1 )
    {
        (m_pOwner->*m_pfnRelease)(entry.pTexture);
        m_map.erase(it);
        return 0;
    }
    return --entry.dwRefCount;
}

// 0x5008F0
GfxTexture* AcquireCachedTextureByName(const LString& strName)
{
    return g_Game.m_mediaTextures.Acquire(strName);
}

// 0x500460
int ReleaseCachedTextureByName(const LString& strName)
{
    return g_Game.m_mediaTextures.Release(strName);
}

// 0x500470
int ReleaseCachedTextureNow(const LString& strName)
{
    return g_Game.m_mediaTextures.ReleaseNow(strName);
}

// 0x500490
int ReleaseParticleTextureNow(const LString& strName)
{
    return g_Game.m_particleTextures.ReleaseNow(strName);
}

// 0x500900
GfxTexture* AcquireParticleTexture(const LString& strName)
{
    return g_Game.m_particleTextures.Acquire(strName);
}
