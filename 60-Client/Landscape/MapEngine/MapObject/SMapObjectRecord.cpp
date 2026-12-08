#include "SMapObjectRecord.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World

// 0xA38EA0
void SMapObjectRecord::ComputeRelativePosition(D3DXVECTOR3* pOut, WORD wRegion) const
{
    g_World.GetOffsetFromCurrentRegion(wRegion, pOut);
    *pOut = vPosition - *pOut;
}
