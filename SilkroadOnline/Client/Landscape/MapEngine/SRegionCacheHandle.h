#pragma once

// SRegionCacheHandle: a reference to a region of g_World's region cache (SWorld::m_regionCache, the
// absolute global 0x01103CDF) held by a function of the map engine (no RTTI, the name is ours). 8 bytes,
// the region twin of SBlockCacheHandle. Release's only known caller is Acquire (0xA1B330); the users of
// Acquire (like those of SBlockCacheHandle::AcquireKey 0xA1B310) are not known yet (both acquires sit
// outside the IDA database's functions).

#include <windows.h>
#include <stddef.h>

struct SRegionCache;

struct SRegionCacheHandle
{
    // 0xA1B330 (no function in the IDA database; thiscall, retn 4): the region wRegionId of the cache,
    // the one held before released. The original stores the whole stacked argument as the key; only its
    // low word is read again.
    SRegionCache* Acquire(WORD wRegionId);
    // 0xA17800 (index ReleaseCacheHandle): the region held given back to the cache.
    void Release();

    DWORD           dwRegionId; // +0x00 the region held (low word)
    SRegionCache*   pRegion;    // +0x04 NULL: none held
};

C_ASSERT(offsetof(SRegionCacheHandle, pRegion) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(sizeof(SRegionCacheHandle) == (sizeof(void*) == 8 ? 16 : 8));
