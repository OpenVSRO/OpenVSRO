#pragma once

// STerrainQuad: the four corners of a terrain block's fitted height plane and the plane's slope vector
// (no RTTI, the name is ours). 60 bytes: STerrainHeightPlane::BuildSlopedTerrainQuad (0x9FAD30) fills it
// through the five-vector constructor 0x9FACC0; SWorld::CollectVisibleWorldBlocks (0xA2B370) projects
// the corners for its horizon test.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

struct STerrainQuad
{
    enum { kCornerCount = 4 };

    STerrainQuad() {}
    // 0x9FACC0 (index AssignFiveVectors): the corners (min x, min z), (max x, min z), (max x, max z),
    // (min x, max z) and the slope.
    STerrainQuad(const D3DXVECTOR3& vCorner0, const D3DXVECTOR3& vCorner1, const D3DXVECTOR3& vCorner2,
                 const D3DXVECTOR3& vCorner3, const D3DXVECTOR3& vSlope)
        : vSlope(vSlope)
    {
        avCorner[0] = vCorner0;
        avCorner[1] = vCorner1;
        avCorner[2] = vCorner2;
        avCorner[3] = vCorner3;
    }

    D3DXVECTOR3 avCorner[kCornerCount];     // +0x00
    D3DXVECTOR3 vSlope;                     // +0x30 (fSlopeX, 1, fSlopeZ)
};

C_ASSERT(FIELD_OFFSET(STerrainQuad, vSlope) == 0x30);
C_ASSERT(sizeof(STerrainQuad) == 60);
