#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LMap

// STrackedSizePool: the block pool of the camera scenario code (g_TrackedSizePool 0xEE93BC; no RTTI,
// name ours; the address accessor 0x62ACC0 is inlined). Freed blocks are kept per block size and
// handed out again for the same size; the tracked allocations also record every live block with its
// size, so Free needs only the pointer. Blocks come from malloc and go back to the CRT only when the
// pool is destroyed. Constructed by the static initializer 0xD6A400 (0x62BC70), destroyed at exit
// (0xD7C1D0 -> 0x62BA80).
struct STrackedSizePool
{
    typedef LVector<void*>::Type                BlockVector;    // the free blocks of one size
    typedef LMap<size_t, BlockVector*>::Type    BucketMap;
    typedef LMap<void*, size_t>::Type           LiveBlockMap;

    enum { BUCKET_RESERVE = 50 };   // the capacity of a new bucket (0x4E63C0)

    // 0x62BC70: the three maps empty.
    STrackedSizePool();
    // 0x62BA80: every bucket's free blocks go back to the CRT (0x62B870), then the bucket; the maps.
    ~STrackedSizePool();

    // 0x4E6420 (index PoolAllocate): a free block of cb bytes, else a new one (malloc). The first
    // request of a size creates its bucket.
    void* Allocate(size_t cb);
    // 0x4E65A0 (index PoolAllocateTracked): Allocate, the block recorded as live with its size.
    void* AllocateTracked(size_t cb);
    // 0x4E6B30: the block p of cb bytes joins the free blocks of its size (the bucket must exist).
    void  ReturnToBucket(void* p, size_t cb);
    // 0x4E6BA0 (index FreeAllocation): the live block p goes back to the free blocks of its size
    // (p must be live; NULL does nothing).
    void  Free(void* p);

    BucketMap       m_mapBuckets;       // +0x00 block size -> its free blocks
    LiveBlockMap    m_mapLive;          // +0x0C the tracked blocks handed out -> their size
    LiveBlockMap    m_map18;            // +0x18 never filled (destroyed with the others)
    void*           m_pLastAllocated;   // +0x24 AllocateTracked
    void*           m_pLastBlock;       // +0x28 AllocateTracked / Free
    size_t          m_cbLastFreed;      // +0x2C Free
};

C_ASSERT(offsetof(STrackedSizePool, m_mapLive) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(STrackedSizePool, m_map18) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(STrackedSizePool, m_pLastAllocated) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(STrackedSizePool, m_cbLastFreed) == (sizeof(void*) == 8 ? 64 : 0x2C));

extern STrackedSizePool g_TrackedSizePool;   // 0x00EE93BC

// 0x4E65E0 (index PoolAllocateTrackedGlobal): g_TrackedSizePool.AllocateTracked(cb) (inlined there).
void* TrackedSizePool_Allocate(size_t cb);
