#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "NavPlaceMath.h"
#include <math.h>                           // sin, cos, acos, sqrt
#include <stdlib.h>                         // rand
#include <d3dx9math.h>                      // D3DXVECTOR3, D3DXVec3Normalize
#include "EngineCommon/EngineMath.h"        // Vector3
#include "NavMesh_new/RegionID.h"           // NavPlace
#include "Landscape/MapEngine/SWorld.h"     // g_World (accessor 0x9EDD60 inlined)

namespace
{
    const float TWO_PI              = 6.2831855f;
    const float HEADING_MIN_LENGTH  = 0.000001f;
    const DWORD MOVE_OUT_OF_MESH    = 0x10000000;   // IRegionManager::ResolveMove result bits
    const DWORD MOVE_BLOCKED        = 0x00000001;

    // pTo - pFrom with pTo brought into the region of pFrom.
    D3DXVECTOR3 RegionDelta(WORD wFromRegion, const float* pFromPos, WORD wToRegion, const float* pToPos)
    {
        D3DXVECTOR3 vOffset;
        g_World.GetRegionOffset(wFromRegion, wToRegion, &vOffset);
        return D3DXVECTOR3(pToPos[0] - pFromPos[0] - vOffset.x,
                           pToPos[1] - pFromPos[1] - vOffset.y,
                           pToPos[2] - pFromPos[2] - vOffset.z);
    }

    void StoreVector(Vector3* pOut, const D3DXVECTOR3& v)
    {
        pOut->x = v.x;
        pOut->y = v.y;
        pOut->z = v.z;
    }

    // The step of 0x9ED6E0 / 0x9ED850: fStep along vDelta from *pPlace (normalised by the region
    // manager), or pTarget when it is not farther away.
    BOOL StepToward(NavPlace* pPlace, const NavPlace* pTarget, D3DXVECTOR3 vDelta, float fStep)
    {
        if ( D3DXVec3LengthSq(&vDelta) <= fStep * fStep )
        {
            *pPlace = *pTarget;
            return FALSE;
        }
        D3DXVec3Normalize(&vDelta, &vDelta);   // Vector3::Normalize 0x410CD0
        vDelta *= fStep;
        pPlace->x += vDelta.x;
        pPlace->y += vDelta.y;
        pPlace->z += vDelta.z;
        // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 16).
        g_pRegionManager->NormalizePlace(pPlace);
        return TRUE;
    }
}

// 0x9C4060
float AngleMinusHalfPiNormalized(float fRadians)
{
    float fAngle = (float)(fRadians - 1.5707963705062866);
    while ( fAngle < 0.0f )
        fAngle = (float)(fAngle + 6.2831854820251465);
    return fAngle;
}

// 0x9EC850
void AngleToDirectionXZ(float fAngle, Vector3* pOutDir)
{
    pOutDir->y = 0.0f;
    pOutDir->x = (float)sin(fAngle);
    pOutDir->z = -(float)cos(fAngle);
}

// 0x9EC9A0
int RandomInRange(int nMin, int nMax)
{
    if ( nMax - nMin > 0 )
        return nMin + rand() % (nMax - nMin);
    return nMin;
}

// 0x9ECC70
float ComputeRegionDistanceXZ(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta)
{
    D3DXVECTOR3 vDelta = RegionDelta(pFrom->wRegionID, &pFrom->x, pTo->wRegionID, &pTo->x);
    vDelta.y = 0.0f;
    if ( pOutDelta )
        StoreVector(pOutDelta, vDelta);
    return (float)sqrt(vDelta.x * vDelta.x + vDelta.z * vDelta.z);
}

// 0x9ECDB0
float ComputeRegionDistance3D(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta)
{
    const D3DXVECTOR3 vDelta = RegionDelta(pFrom->wRegionID, &pFrom->x, pTo->wRegionID, &pTo->x);
    if ( pOutDelta )
        StoreVector(pOutDelta, vDelta);
    return (float)sqrt(vDelta.x * vDelta.x + vDelta.y * vDelta.y + vDelta.z * vDelta.z);
}

// 0x9ECF10
void ComputeWorldPositionDelta(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta)
{
    const D3DXVECTOR3 vDelta = RegionDelta(pFrom->wRegionID, &pFrom->x, pTo->wRegionID, &pTo->x);
    if ( pOutDelta )
        StoreVector(pOutDelta, vDelta);
}

// 0x9ED130
void HeadingFromVector(const Vector3* pDir, float* pfHeading)
{
    const float fLength = (float)sqrt(pDir->y * pDir->y + pDir->x * pDir->x + pDir->z * pDir->z);
    if ( fLength <= HEADING_MIN_LENGTH )
        return;
    const float fAngle = (float)acos(-pDir->z / fLength);
    *pfHeading = pDir->x < 0.0f ? TWO_PI - fAngle : fAngle;
}

// 0x9ED1E0
float ComputeRegionDistanceSquared(const WORD* pRegionA, const float* pPosA,
                                   const WORD* pRegionB, const float* pPosB, Vector3* pOutDelta)
{
    const D3DXVECTOR3 vDelta = RegionDelta(*pRegionA, pPosA, *pRegionB, pPosB);
    if ( pOutDelta )
        StoreVector(pOutDelta, vDelta);
    return vDelta.x * vDelta.x + vDelta.y * vDelta.y + vDelta.z * vDelta.z;
}

// 0x9ED390
void MoveTowardPositionStepwise(NavPlace* pPlace, const NavPlace* pTarget, float fStep)
{
    Vector3 vDirection;
    const float fDistance = ComputeRegionDistanceXZ(pPlace, pTarget, &vDirection);
    D3DXVECTOR3 vStep(vDirection.x, 0.0f, vDirection.z);
    D3DXVec3Normalize(&vStep, &vStep);   // Vector3::Normalize 0x410CD0
    vStep *= fStep;

    float fRemaining = fDistance;
    while ( fRemaining > 0.0f )
    {
        fRemaining -= fStep;
        NavPlace next = *pPlace;
        next.x += vStep.x;
        next.y += vStep.y;
        next.z += vStep.z;
        // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 12).
        const DWORD dwResult = g_pRegionManager->ResolveMove(1, 1, pPlace, &next, NULL, NULL);
        if ( dwResult & MOVE_OUT_OF_MESH )
            break;
        *pPlace = next;
        if ( dwResult & MOVE_BLOCKED )
            break;
    }
}

// 0x9ED6E0
BOOL MoveTowardPosition(NavPlace* pPlace, const NavPlace* pTarget, float fStep)
{
    Vector3 vDelta;
    ComputeWorldPositionDelta(pPlace, pTarget, &vDelta);
    return StepToward(pPlace, pTarget, D3DXVECTOR3(vDelta.x, vDelta.y, vDelta.z), fStep);
}

// 0x9ED850
BOOL MoveTowardPositionHorizontal(NavPlace* pPlace, const NavPlace* pTarget, float fStep)
{
    Vector3 vDelta;
    ComputeWorldPositionDelta(pPlace, pTarget, &vDelta);
    return StepToward(pPlace, pTarget, D3DXVECTOR3(vDelta.x, 0.0f, vDelta.z), fStep);
}
