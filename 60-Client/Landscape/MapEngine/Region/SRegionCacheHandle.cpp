#include "SRegionCacheHandle.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: the region cache

// 0xA1B330
SRegionCache* SRegionCacheHandle::Acquire(WORD wRegionId)
{
    Release();
    pRegion = g_World.m_regionCache.Acquire(wRegionId);
    dwRegionId = wRegionId;
    return pRegion;
}

// 0xA17800
void SRegionCacheHandle::Release()
{
    if ( pRegion )
    {
        g_World.m_regionCache.Release((WORD)dwRegionId);
        pRegion = NULL;
    }
}
