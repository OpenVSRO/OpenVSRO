#include "SIsBig.h"
#include "SWorld.h"         // g_World: the model loader and its counter
#include "Landscape/MapEngine/MapObject/SModelNameEntry.h"
#include "Client/Object/CCompoundObj.h"

namespace
{
    // The empty-box sentinels of the constructor (9.9999997e37).
    const float kBoundsHuge = 1e38f;
    // The sentinels of ComputeRotatedBounds.
    const float kRotatedBoundsHuge = 9999999.0f;
}

// 0x00EC5934 (static initialiser 0xD76980)
const LString SIsBig::s_strDefaultAnimation("default");

// 0xA30F20 (free, index ComputeRotatedBounds): the axis-aligned bounds of the box (vMin, vMax) turned
// by fYaw about Y (pfOut: min.xyz, max.xyz).
static float* ComputeRotatedBounds(float* pfOut, const D3DXVECTOR3& vMin, const D3DXVECTOR3& vMax, float fYaw)
{
    D3DXMATRIX matRotation;
    D3DXMatrixRotationY(&matRotation, -fYaw);
    D3DXVECTOR3 vRotatedMin(kRotatedBoundsHuge, kRotatedBoundsHuge, kRotatedBoundsHuge);
    D3DXVECTOR3 vRotatedMax(-kRotatedBoundsHuge, -kRotatedBoundsHuge, -kRotatedBoundsHuge);
    for ( int i = 0; i < 8; ++i )
    {
        D3DXVECTOR3 vCorner((i & 1) ? vMax.x : vMin.x, (i & 2) ? vMax.y : vMin.y, (i & 4) ? vMax.z : vMin.z);
        D3DXVec3TransformCoord(&vCorner, &vCorner, &matRotation);
        D3DXVec3Minimize(&vRotatedMin, &vRotatedMin, &vCorner);
        D3DXVec3Maximize(&vRotatedMax, &vRotatedMax, &vCorner);
    }
    pfOut[0] = vRotatedMin.x;
    pfOut[1] = vRotatedMin.y;
    pfOut[2] = vRotatedMin.z;
    pfOut[3] = vRotatedMax.x;
    pfOut[4] = vRotatedMax.y;
    pfOut[5] = vRotatedMax.z;
    return pfOut;
}

// 0xA39170 (CInstPool's first construction of the item)
SIsBig::SIsBig()
{
    vLocalMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vLocalMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    worldBox.vMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    worldBox.vMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    dw33 = 1;
    dwPlacementKey = 0;
}

// 0xA38D20
void SIsBig::ResetForPool(int bAcquire)
{
    if ( !bAcquire )
        return;
    pResource = NULL;
    fade.fAlpha = 0.0f;
    fade.byState = SMapObjectFade::STATE_HIDDEN;
    pName = NULL;
    dwPlacementKey = 0;
}

// 0xA38F60
BOOL SIsBig::EnsureMapObjectResource()
{
    if ( pResource || !pName )
        return FALSE;
    pResource = g_World.LoadObjectModel(pName->strName, 0, 1);
    ++g_World.m_nLoadedObjectModels;
    pResource->SetYaw(record.fYaw);
    D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    pResource->SetPosition(&vOrigin);
    pResource->SetPosition(&record.vPosition);

    const float* pfBounds = static_cast<const float*>(pResource->GetBounds());
    float afRotated[6];
    ComputeRotatedBounds(afRotated, D3DXVECTOR3(pfBounds[0], pfBounds[1], pfBounds[2]),
                         D3DXVECTOR3(pfBounds[3], pfBounds[4], pfBounds[5]), record.fYaw);
    vLocalMin = D3DXVECTOR3(afRotated[0], afRotated[1], afRotated[2]);
    vLocalMax = D3DXVECTOR3(afRotated[3], afRotated[4], afRotated[5]);
    fade.SetRadiusFromBounds(static_cast<const float*>(pResource->GetBounds()));
    return TRUE;
}

// 0xA38DA0
void* SIsBig::FindAnimation(const LString& strName, short nArg)
{
    return pResource->FindOrCreateAnimation(1, strName, nArg);
}

// 0xA38DC0
void* SIsBig::PlayAnimation(const LString& strName, short nState)
{
    void* pAnimation = FindAnimation(strName, nState);
    if ( !pAnimation )
        return NULL;
    int nIndex = pResource->GetAttachedOperationIndex(pAnimation);
    if ( nIndex == 0 )
    {
        record.wState = (WORD)nState;
        pResource->QueueGeometryCommandTypeZero(pAnimation, 1.0f, 0, 1.0f, 0);
    }
    else if ( nIndex == 1 )
    {
        pResource->QueueGeometryCommandTypeOne(pAnimation, 0, 0, 1.0f, 0);
    }
    return pAnimation;
}

// (inline in 0xA33670 / 0xA34A90)
void SIsBig::UpdateWorldBounds()
{
    record.ComputeRelativePosition(&vWorldPosition, record.wRegionId);
    worldBox.vMin = vWorldPosition + vLocalMin;
    worldBox.vMax = vLocalMax + vWorldPosition;
    worldBox.ComputeCorners();
    if ( pResource )
        pResource->SetPosition(&vWorldPosition);
}
