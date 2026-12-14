#pragma once

// SShadowBatchList: the blocks' terrain quads of the projected shadow being drawn (the static object
// 0x00EF1EB0 of DynamicShadow.cpp, SWorld::s_shadowBatches; no RTTI, the name is ours). The gathers
// empty it (nCount 0) and fill one batch per block; the shadow draws walk the nCount batches.

#include <windows.h>
#include "Landscape/MapEngine/SShadowTriangleBatch.h"

struct SShadowBatchList
{
    enum { kMaxBatches = 10 };

    // 0x9F2B50 (index FindOrAppendShadowTriangleBatch): the batch of dwBlockKey; a new one (its
    // vertices emptied, the key and the position set) after the last when there is none.
    SShadowTriangleBatch* FindOrAppend(DWORD dwBlockKey, const D3DXVECTOR3* pBlockPosition);

    int                     nCount;                 // +0x00
    SShadowTriangleBatch    aBatch[kMaxBatches];    // +0x04
};

C_ASSERT(FIELD_OFFSET(SShadowBatchList, aBatch) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SShadowBatchList) == (sizeof(void*) == 8 ? 408 : 0x144));
