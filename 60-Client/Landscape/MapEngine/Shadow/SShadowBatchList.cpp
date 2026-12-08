#include "SShadowBatchList.h"

// 0x9F2B50. BUG(CL-1701): no check against kMaxBatches (a shadow over more than ten blocks writes past
// the list).
SShadowTriangleBatch* SShadowBatchList::FindOrAppend(DWORD dwBlockKey, const D3DXVECTOR3* pBlockPosition)
{
    for ( int i = 0; i < nCount; ++i )
    {
        if ( aBatch[i].dwBlockKey == dwBlockKey )
            return &aBatch[i];
    }
    SShadowTriangleBatch& batch = aBatch[nCount];
    batch.vecVertex.clear();
    batch.dwBlockKey = dwBlockKey;
    batch.vBlockPosition = *pBlockPosition;
    ++nCount;
    return &batch;
}
