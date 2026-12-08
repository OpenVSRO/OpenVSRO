#include "SBlockCacheHandle.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: the block cache

// 0xA1B2D0
SBlockCache* SBlockCacheHandle::Acquire(int nBlockX, int nBlockZ)
{
    Release();
    if ( nBlockX < 0 || nBlockZ < 0 )
        return NULL;
    dwKey = (DWORD)(nBlockX | (nBlockZ << 12)) << 8;
    pBlock = g_World.m_blockCache.Acquire(dwKey);
    return pBlock;
}

// 0xA177E0
void SBlockCacheHandle::Release()
{
    if ( pBlock )
    {
        g_World.m_blockCache.Release(dwKey);
        pBlock = NULL;
    }
}
