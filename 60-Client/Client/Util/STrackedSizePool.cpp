#include "STrackedSizePool.h"
#include <stdlib.h>   // malloc / free

// 0x00EE93BC (static initializer 0xD6A400, atexit destructor 0xD7C1D0)
STrackedSizePool g_TrackedSizePool;

// 0x62BC70
STrackedSizePool::STrackedSizePool()
{
    // m_pLastAllocated .. m_cbLastFreed are left to the static zero fill, as in the original.
}

// 0x62BA80
STrackedSizePool::~STrackedSizePool()
{
    for ( BucketMap::iterator it = m_mapBuckets.begin(); it != m_mapBuckets.end(); ++it )
    {
        BlockVector* pBucket = it->second;
        if ( !pBucket )
            continue;
        // 0x62B870: the bucket's blocks back to the CRT, then the bucket itself.
        for ( BlockVector::iterator itBlock = pBucket->begin(); itBlock != pBucket->end(); ++itBlock )
            free(*itBlock);
        delete pBucket;
    }
    m_mapBuckets.clear();
}

// 0x4E6420
void* STrackedSizePool::Allocate(size_t cb)
{
    BlockVector* pBucket;
    BucketMap::iterator it = m_mapBuckets.find(cb);
    if ( it == m_mapBuckets.end() )
    {
        pBucket = new BlockVector;              // 0x4E63C0
        pBucket->reserve(BUCKET_RESERVE);
        m_mapBuckets.insert(BucketMap::value_type(cb, pBucket));
    }
    else
    {
        pBucket = it->second;
    }

    if ( pBucket->empty() )
        return malloc(cb);
    void* p = pBucket->back();
    pBucket->pop_back();
    return p;
}

// 0x4E65A0
void* STrackedSizePool::AllocateTracked(size_t cb)
{
    void* p = Allocate(cb);
    m_pLastAllocated = p;
    m_pLastBlock = p;
    m_mapLive.insert(LiveBlockMap::value_type(p, cb));
    return m_pLastAllocated;
}

// 0x4E6B30
void STrackedSizePool::ReturnToBucket(void* p, size_t cb)
{
    if ( !p || !cb )
        return;
    m_mapBuckets.find(cb)->second->push_back(p);
}

// 0x4E6BA0
void STrackedSizePool::Free(void* p)
{
    if ( !p )
        return;
    m_pLastBlock = p;
    LiveBlockMap::iterator it = m_mapLive.find(p);
    m_cbLastFreed = it->second;
    ReturnToBucket(p, m_cbLastFreed);
    m_mapLive.erase(it);
}

// 0x4E65E0
void* TrackedSizePool_Allocate(size_t cb)
{
    return g_TrackedSizePool.AllocateTracked(cb);
}
