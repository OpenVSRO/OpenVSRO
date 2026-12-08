#include "STerrainHeightPlane.h"
#include "STerrainQuad.h"

namespace
{
    // The side of a terrain block.
    const float kBlockSize = 320.0f;
}

// 0x9FAD30
STerrainQuad* STerrainHeightPlane::BuildSlopedTerrainQuad(STerrainQuad* pQuad, float fMinX, float fMinZ,
                                                          float fMaxX, float fMaxZ, int nMode) const
{
    float fHeight = fHeightBase;
    if ( nMode == QUAD_BELOW )
        fHeight = fHeightBase - fMaxDeviation;
    else if ( nMode == QUAD_ABOVE )
        fHeight = fMaxDeviation + fHeightBase;
    float fDropX = fSlopeX * kBlockSize;
    float fDropZ = kBlockSize * fSlopeZ;
    float fHeightMaxX = fHeight - fDropX;
    *pQuad = STerrainQuad(D3DXVECTOR3(fMinX, fHeight, fMinZ),
                          D3DXVECTOR3(fMaxX, fHeightMaxX, fMinZ),
                          D3DXVECTOR3(fMaxX, fHeightMaxX - fDropZ, fMaxZ),
                          D3DXVECTOR3(fMinX, fHeight - fDropZ, fMaxZ),
                          D3DXVECTOR3(fSlopeX, 1.0f, fSlopeZ));
    return pQuad;
}
