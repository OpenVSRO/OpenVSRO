#pragma once

// SShadowTriangleBatch: the terrain quads of one block under a projected shadow (an entry of
// SShadowBatchList; no RTTI, the name is ours; DynamicShadow.cpp). 32 bytes. The quads are triangle
// fans of 4 vertices in the block's frame (the block's position is the draw's world translation),
// each with its texture coordinates in the shadow (SWorld::GatherShadowSlotTriangles 0x9F2F80 /
// GatherProjectedTriangles 0x9F3C10).

#include <windows.h>
#include <d3dx9math.h>                          // D3DXVECTOR3
#include "BSLib/PoolStl.h"                      // LVector
#include "Landscape/MapEngine/SDecalVertex.h"

struct SShadowTriangleBatch
{
    DWORD                           dwBlockKey;     // +0x00
    D3DXVECTOR3                     vBlockPosition; // +0x04
    LVector<SDecalVertex>::Type     vecVertex;      // +0x10 4 per quad
};

C_ASSERT(FIELD_OFFSET(SShadowTriangleBatch, vBlockPosition) == 0x04);
C_ASSERT(FIELD_OFFSET(SShadowTriangleBatch, vecVertex)      == 0x10);
C_ASSERT(sizeof(SShadowTriangleBatch) == (sizeof(void*) == 8 ? 40 : 32));
