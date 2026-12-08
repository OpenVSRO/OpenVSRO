#pragma once

// STerrainHeightPlane: the height plane fitted to a terrain block (SBlockCache +0xB92; no RTTI, the
// name is ours). 16 bytes, packed like SWorld. SBlockCache::FitTerrainHeightPlanes (0x9FB500) fits it
// to the 289 vertices by least squares: height ~ fHeightBase - fSlopeX * x - fSlopeZ * z (x, z from the
// block's corner), every vertex within fMaxDeviation of it. SWorld::CollectVisibleWorldBlocks (0xA2B370)
// tests the block against the horizon with the plane lowered (and raised) by fMaxDeviation.

#include <windows.h>

struct STerrainQuad;

#pragma pack(push, 1)

struct STerrainHeightPlane
{
    enum
    {
        QUAD_PLANE  = 0,    // BuildSlopedTerrainQuad: the plane itself
        QUAD_BELOW  = 1,    //                         lowered by fMaxDeviation
        QUAD_ABOVE  = 2,    //                         raised by fMaxDeviation
    };

    // 0x9FAD30 (index BuildSlopedTerrainQuad): the plane's quad over the box (fMinX, fMinZ) .. (fMaxX,
    // fMaxZ) (a block side, 320 units), shifted by nMode (QUAD_*).
    STerrainQuad* BuildSlopedTerrainQuad(STerrainQuad* pQuad, float fMinX, float fMinZ, float fMaxX,
                                         float fMaxZ, int nMode) const;

    float   fSlopeX;        // +0x00
    float   fSlopeZ;        // +0x04
    float   fMaxDeviation;  // +0x08 the largest distance of a vertex from the plane
    float   fHeightBase;    // +0x0C the plane's height at the block's corner
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(STerrainHeightPlane, fSlopeZ)       == 0x04);
C_ASSERT(FIELD_OFFSET(STerrainHeightPlane, fMaxDeviation) == 0x08);
C_ASSERT(FIELD_OFFSET(STerrainHeightPlane, fHeightBase)   == 0x0C);
C_ASSERT(sizeof(STerrainHeightPlane) == 16);
