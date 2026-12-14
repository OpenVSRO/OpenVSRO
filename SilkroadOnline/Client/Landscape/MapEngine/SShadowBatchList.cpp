#include "Landscape/MapEngine/SShadowBatchList.h"

// 0x9F2B50. NULL for an eleventh block: the list holds kMaxBatches (the original appends past it).
SShadowTriangleBatch* SShadowBatchList::FindOrAppend(DWORD dwBlockKey, const D3DXVECTOR3* pBlockPosition)
{
    for ( int i = 0; i < nCount; ++i )
    {
        if ( aBatch[i].dwBlockKey == dwBlockKey )
            return &aBatch[i];
    }
    if ( nCount >= kMaxBatches )
        return NULL;
    SShadowTriangleBatch& batch = aBatch[nCount];
    batch.vecVertex.clear();
    batch.dwBlockKey = dwBlockKey;
    batch.vBlockPosition = *pBlockPosition;
    ++nCount;
    return &batch;
}
