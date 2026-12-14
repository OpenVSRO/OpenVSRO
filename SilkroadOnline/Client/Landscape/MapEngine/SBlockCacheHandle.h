#pragma once

// SBlockCacheHandle: a reference to a block of g_World's block cache (SWorld::m_blockCache, the absolute
// global 0x01103D07) held by a function of the map engine (no RTTI, the name is ours). 8 bytes, a stack
// local of the shadow triangle gathers (0x9EF640 / 0x9F0D40 / 0x9F2F80 / 0x9F3C10 / 0x9F42D0, F6) and of
// GetCachedWaterHeightOrDefault (0xA23490, F7). The callers clear pBlock first and call Release when
// they are done (no constructor or destructor of its own is known).

#include <windows.h>
#include <stddef.h>

struct SBlockCache;

struct SBlockCacheHandle
{
    // 0xA1B2D0 (index AcquirePackedCoordinateHandle): the block (nBlockX, nBlockZ) of the cache
    // (key (x | z << 12) << 8), the one held before released; NULL (and nothing held) for a negative
    // coordinate.
    SBlockCache* Acquire(int nBlockX, int nBlockZ);
    // 0xA1B310 (no function in the IDA database; thiscall, retn 4): Acquire by a block key.
    SBlockCache* AcquireKey(DWORD dwBlockKey)
    {
        return Acquire((dwBlockKey >> 8) & 0xFFF, dwBlockKey >> 20);
    }
    // 0xA177E0 (index ReleaseCacheHandle): the block held given back to the cache.
    void Release();

    DWORD           dwKey;      // +0x00 the block key held
    SBlockCache*    pBlock;     // +0x04 NULL: none held
};

C_ASSERT(offsetof(SBlockCacheHandle, pBlock) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(sizeof(SBlockCacheHandle) == (sizeof(void*) == 8 ? 16 : 8));
