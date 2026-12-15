#include "SR_GameServer/GObjMoverByDest.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjMoverByCmd.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "NavMesh_new/RegionID.h"

// ---------------------------------------------------------------------------------------------
// CGObjMoverByDest

void CGObjMoverByDest::Refresh()
{
    SetSpeedMode(m_pMove->bySpeedMode);
    Turn(0.0f);
}

BOOL CGObjMoverByDest::IsRegionNear(WORD wRegionID)
{
    WORD wOwnerRegionID;
    m_pOwner->GetRegionID(&wOwnerRegionID);
    return abs((int)(wRegionID & 0xFF) - (int)(wOwnerRegionID & 0xFF)) < 2
        && abs((int)(wRegionID >> 8) - (int)(wOwnerRegionID >> 8)) < 2;
}

BOOL CGObjMoverByDest::Start(const GOBJ_MOVE_INFO* pInfo)
{
    if (!IsRegionNear(pInfo->wRegionID))
        return FALSE;

    // The distance on X / Z from the current destination (the move of the owner) to the new.
    float fCurX = (float)m_pMove->x;
    float fCurZ = (float)m_pMove->z;
    float fNewX = (float)pInfo->x;
    float fNewZ = (float)pInfo->z;
    float fDX = fNewX - fCurX;
    float fDZ = fNewZ - fCurZ;
    float fSquare = fDZ * fDZ + fDX * fDX;
    float fDistance = (float)sqrt(fSquare);
    if (fDistance <= 5.0f && m_pOwner->IsMoving())
        return FALSE;

    GOBJ_MOVE_INFO* pMove = m_pMove;
    pMove->byType = pInfo->byType;
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        pMove->fAngle = pInfo->fAngle;
        pMove->byFlags = pInfo->byFlags;
    }
    else
    {
        pMove->wRegionID = pInfo->wRegionID;
        pMove->x = pInfo->x;
        pMove->y = pInfo->y;
        pMove->z = pInfo->z;
    }
    WORD wRegionID;
    m_wStartRegionID = *m_pOwner->GetRegionID(&wRegionID);
    const GOBJ_PLACE& place = m_pOwner->GetPlace();
    m_vStart.x = place.x;
    m_vStart.y = place.y;
    m_vStart.z = place.z;
    Turn(0.0f);
    m_bMoving = 1;
    return TRUE;
}

void CGObjMoverByDest::Stop(float fAngle)
{
    const GOBJ_PLACE& place = m_pOwner->GetPlace();
    Vector3 vPos = { place.x, place.y, place.z };
    m_pMove->x = (int)vPos.x;
    m_pMove->y = (int)vPos.y;
    m_pMove->z = (int)vPos.z;
    m_pOwner->SetDirection(fAngle);
    m_bMoving = 0;
}

BOOL CGObjMoverByDest::GetStep(float fElapsed, Vector3* pStep)
{
    if (m_bMoving != 1)
        return FALSE;
    if (HasArrived() == 1)
    {
        // Notify clients that destination-based movement has ended. Without this,
        // clients keep predicting movement until a later position correction.
        m_pOwner->StopMove(m_pOwner->GetMoveAngle(), 1);
        return FALSE;
    }

    // The elapsed time (the binary passes the bits of the step pointer; Turn does not read it).
    Turn(fElapsed);
    CalcStep(pStep, fElapsed);

    // The offset from the owner to the destination; a longer step is cut to it.
    WORD wDestRegionID = m_pMove->wRegionID;
    const GOBJ_PLACE& place = m_pOwner->GetPlace();
    Vector3 vDest = { (float)m_pMove->x, (float)m_pMove->y, (float)m_pMove->z };
    Vector3 vPos = { place.x, place.y, place.z };
    WORD wRegionID;
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &vPos, &vDest, m_pOwner->GetRegionID(&wRegionID), &wDestRegionID);
    float fSquare = pStep->y * pStep->y + pStep->x * pStep->x + pStep->z * pStep->z;
    float fStep = (float)sqrt(fSquare);
    fSquare = vOffset.x * vOffset.x + vOffset.y * vOffset.y + vOffset.z * vOffset.z;
    float fDest = (float)sqrt(fSquare);
    if (fStep > fDest)
    {
        pStep->x = vOffset.x;
        pStep->y = vOffset.y;
        pStep->z = vOffset.z;
    }
    return TRUE;
}

void CGObjMoverByDest::Turn(float fElapsed)
{
    Vector3 vDest;
    vDest.x = (float)m_pMove->x;
    vDest.y = 0.0f;
    vDest.z = (float)m_pMove->z;
    float fAngle = m_pOwner->GetAngleTo(&vDest, m_pMove->wRegionID);
    m_pOwner->SetDirection(fAngle);
}

BOOL CGObjMoverByDest::IsTurning()
{
    if (!m_bMoving)
        return FALSE;
    float fAngle = GetAngle();
    Vector3 vDest;
    vDest.x = (float)m_pMove->x;
    vDest.y = 0.0f;
    vDest.z = (float)m_pMove->z;
    double delta = fAngle - m_pOwner->GetAngleTo(&vDest, m_pMove->wRegionID);
    if (delta > EngineAngle::Pi)
        delta -= EngineAngle::TwoPi;
    else if (delta < -EngineAngle::Pi)
        delta += EngineAngle::TwoPi;
    return fabs(delta) > 5.0 * EngineAngle::RadiansPerDegree;
}

// The direction is (cos, 0, sin) of the angle (CGObjMobile slot 230).
float CGObjMoverByDest::GetAngle()
{
    return (float)atan2((double)m_pOwner->m_vDir.z, (double)m_pOwner->m_vDir.x);
}

BOOL CGObjMoverByDest::HasArrived()
{
    WORD wDestRegionID = m_pMove->wRegionID;
    const GOBJ_PLACE& place = m_pOwner->GetPlace();
    WORD wRegionID;

    Vector3 vDest = { (float)m_pMove->x, (float)m_pMove->y, (float)m_pMove->z };
    Vector3 vPos = { place.x, place.y, place.z };
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &vPos, &vDest, m_pOwner->GetRegionID(&wRegionID), &wDestRegionID);
    float fSquare = vOffset.y * vOffset.y + vOffset.x * vOffset.x + vOffset.z * vOffset.z;
    if ((float)sqrt(fSquare) <= 0.5f)
        return TRUE;

    // Past the destination: the ways to the destination and back to the start point apart.
    Vector3 vDestXZ = { (float)m_pMove->x, 0.0f, (float)m_pMove->z };
    Vector3 vToDest;
    RegionID::GetOffsetXZ(&vToDest, &vPos, &vDestXZ, m_pOwner->GetRegionID(&wRegionID),
                       &wDestRegionID);
    Vector3 vPos2 = { place.x, place.y, place.z };
    Vector3 vToStart;
    RegionID::GetOffsetXZ(&vToStart, &vPos2, &m_vStart, m_pOwner->GetRegionID(&wRegionID),
                       &m_wStartRegionID);
    float fDot = vToStart.z * vToDest.z + vToStart.x * vToDest.x;
    return fDot > 0.0f;
}
