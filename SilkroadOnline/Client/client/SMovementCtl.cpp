#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "SGWndRuntimeClass.h"
#include "SMovementCtl.h"
#include <math.h>                           // sqrt, cos
#include "CICharactor.h"
#include "CICPlayer.h"                      // g_pLocalPlayer
#include "CObjChild.h"                      // CObjChild::KillTimer (CGInterface's base)
#include "CGInterface.h"
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

CICharactor* g_pLocalMovementOwner = NULL;   // 0x00EEF5F0

// --- foreign globals ----------------------------------------------------------------------------------
// The client's region manager (sro_client 0x0111A02C) is the shared NavMesh_new g_pRegionManager.
extern SGWndRuntimeClass g_CICPlayerRuntimeClass;   // 0x00EF1B44  CICPlayer (the local character's class)
extern SGWndRuntimeClass g_CICCosRuntimeClass;   // 0x00EEF6F0  CICCos

// --- foreign functions --------------------------------------------------------------------------------

namespace
{
    const float  kPi            = 3.1415927f;
    const float  kTwoPi         = 6.2831855f;
    // TurnTowards: 3*PI radians per second (the constant 0xDE3128).
    const double kTurnSpeed     = 9.424777984619141;
    // AdjustMovementDirection: cos(10 degrees) is the "straight ahead" limit.
    const float  kStraightAngle = 0.17453292f;
    // Squared distances: 5 units to the server position ends a correction.
    const float  kCorrectionDistanceSq = 25.0f;
    const DWORD  kCorrectionIntervalMs = 500;
    // ValidateDestinationDistance: the owner may lag 50 units behind the server position.
    const float  kMaxServerLag  = 50.0f;
    const float  kMaxSpeedScale = 3.0f;

    // Result bits of IRegionManager::ResolveMove.
    const DWORD  kMoveRefused   = 0x10000000;
    const DWORD  kMoveCollided  = 0x00000001;

    // The CGInterface timer killed when a heading move of the local player restarts.
    const DWORD  kInterfaceTurnTimer = 7;

    // Not in the original (fix): within this distance an owner that passes its destination along its
    // walking direction counts as arrived (AdvanceMovement).
    const float  kArrivalPassRange = 5.0f;

    float Dot(const Vector3& a, const Vector3& b)
    {
        return a.y * b.y + a.x * b.x + a.z * b.z;
    }

    // CGInterface derives from CObjChild at +0 (the view only names its fields).
    CObjChild* GetInterfaceObject()
    {
        return g_pCGInterface;
    }

    // The shared IRegionManager types the moving object as the server's CGObj; the client passes its
    // character.
    CGObj* AsMoveObject(CICharactor* pCharacter)
    {
        return reinterpret_cast<CGObj*>(pCharacter);
    }
}

// 0x9E0CD0
SMovementCtl::SMovementCtl()
{
    // The three position blocks: cell, mesh object, region and position (not the heading of the
    // first two, exact).
    destPos.place.dw00 = 0;
    destPos.place.dw04 = 0;
    destPos.place.wRegionID = 0;
    destPos.place.x = 0.0f;
    destPos.place.y = 0.0f;
    destPos.place.z = 0.0f;
    serverDest.place.dw00 = 0;
    serverDest.place.dw04 = 0;
    serverDest.place.wRegionID = 0;
    serverDest.place.x = 0.0f;
    serverDest.place.y = 0.0f;
    serverDest.place.z = 0.0f;
    serverPos.place.dw00 = 0;
    serverPos.place.dw04 = 0;
    serverPos.place.wRegionID = 0;
    serverPos.place.x = 0.0f;
    serverPos.place.y = 0.0f;
    serverPos.place.z = 0.0f;
    serverPos.fAngle = 0.0f;

    fSpeedScale        = 1.0f;
    pOwner             = NULL;
    fUnknown90         = 0.0f;
    bLocalControl      = 0;
    bCorrecting        = 0;
    fCorrectDot        = 0.0f;
    dwCorrectTick      = 0;
    fTurnGoal          = 0.0f;
    dwCorrectCountdown = 0;
    dwTurnTick         = 0;
    bTurning           = 0;
}

// 0x9DFFD0
int SMovementCtl::Initialize(CICharactor* pNewOwner)
{
    pOwner      = pNewOwner;
    bRun        = 0;
    byMode      = MODE_NONE;
    byTurnFlags = 0;
    bAdvancing  = 0;
    bMoving     = 0;
    return 0;
}

// 0x9E0000
void SMovementCtl::SetActive(int bActive)
{
    bLocalControl = bActive;
    if (bActive)
        g_pLocalMovementOwner = pOwner;
}

// 0x9E0020
float SMovementCtl::GetOwnerHeading() const
{
    return pOwner->m_fYaw;
}

// 0x9E0050
void SMovementCtl::SetHeadingImmediate(float fHeading)
{
    pOwner->SetAngle(fHeading);
    AngleToDirectionXZ(fHeading, &vDirection);
    byTurnFlags &= ~TURN_IN_PROGRESS;
    bTurning = 0;
}

// 0x9E0090
void SMovementCtl::SetTargetHeading(float fHeading)
{
    AngleToDirectionXZ(fHeading, &vServerDir);
    serverPos.fAngle = fHeading;
}

// 0x9E00D0
int SMovementCtl::ClearMovementState()
{
    bMoving    = 0;
    bAdvancing = 0;
    byMode     = MODE_NONE;
    return 0;
}

// 0x9E00F0
void SMovementCtl::ResetMovement(int nUnused1, int nUnused2, float fHeading)
{
    if (!bLocalControl)
    {
        if (bCorrecting)
        {
            bCorrecting = 0;
            fSpeedScale = 1.0f;
        }
        SetHeadingImmediate(fHeading);
        SetTargetHeading(fHeading);
    }
    bMoving    = 0;
    bAdvancing = 0;
    byMode     = MODE_NONE;
}

// 0x9E0160
void SMovementCtl::ClearMovementFlags(float fHeading, BYTE byMask, int bApplyToOwner)
{
    byTurnFlags &= ~byMask;
    if (bApplyToOwner)
        SetHeadingImmediate(fHeading);
    SetTargetHeading(fHeading);
}

// 0x9E0290
void SMovementCtl::SetDirection(const Vector3* pDir)
{
    vDirection = *pDir;
    vDirection.Normalize();   // 0x410CD0
    float fHeading = GetOwnerHeading();
    HeadingFromVector(&vDirection, &fHeading);
    pOwner->SetAngle(fHeading);
    byTurnFlags &= ~TURN_IN_PROGRESS;
    bTurning = 0;
}

// 0x9E02F0
void SMovementCtl::TurnTowards(float fGoal, DWORD dwElapsedMs)
{
    // The rest of the turn and its sign, the shorter way round.
    float fRest = fGoal - GetOwnerHeading();
    float fSign = 1.0f;
    if (fRest < 0.0f)
    {
        fSign = -1.0f;
        fRest = fRest * -1.0f;
    }
    if (fRest > kPi)
    {
        fSign = -1.0f * fSign;
        fRest = kTwoPi - fRest;
    }

    float fStep = (float)((double)dwElapsedMs * kTurnSpeed / 1000.0);
    fTurnGoal = fGoal;

    float fAngle = fGoal;
    if (fStep <= fRest)
    {
        // Not there yet: one step, wrapped into [0, 2*PI). The facing direction already points at
        // the goal.
        byTurnFlags |= TURN_IN_PROGRESS;
        bTurning = 1;
        fAngle = fStep * fSign + GetOwnerHeading();
        while (fAngle < 0.0f)
            fAngle += kTwoPi;
        while (fAngle >= kTwoPi)
            fAngle -= kTwoPi;
        AngleToDirectionXZ(fTurnGoal, &vDirection);
        dwTurnTick = pOwner->m_dwElapsedTime;
    }
    else
    {
        byTurnFlags &= ~TURN_IN_PROGRESS;
        bTurning = 0;
        AngleToDirectionXZ(fGoal, &vDirection);
    }
    pOwner->SetAngle(fAngle);
}

// 0x9E0470
void SMovementCtl::SetTargetDirection(const Vector3* pDir)
{
    vServerDir = *pDir;
    vServerDir.Normalize();   // 0x410CD0
    HeadingFromVector(&vServerDir, &serverPos.fAngle);
}

// 0x9E04B0
int SMovementCtl::StartMovementToPosition(WORD wRegion, const Vector3* pDest)
{
    destPos.place.wRegionID = wRegion;
    byMode = MODE_TO_POSITION;
    destPos.place.pos = *pDest;
    bAdvancing = 1;

    NavPlace ownerPlace = pOwner->GetCurrentPlace();
    ComputeRegionDistanceXZ(&ownerPlace, &destPos.place, &vDirection);
    vDirection.Normalize();   // 0x410CD0
    float fHeading = GetOwnerHeading();
    HeadingFromVector(&vDirection, &fHeading);
    SetHeadingImmediate(fHeading);
    SetTargetHeading(fHeading);
    return 1;
}

// 0x9E0550
int SMovementCtl::BeginMoveToPosition(WORD wRegion, const D3DXVECTOR3* pDest)
{
    ClearMovementFlags(GetOwnerHeading(), TURN_KEYS, 0);

    destPos.place.wRegionID = wRegion;
    byMode = MODE_TO_POSITION;
    destPos.place.x = pDest->x;
    destPos.place.y = pDest->y;
    destPos.place.z = pDest->z;
    serverDest = destPos;
    bMoving    = 1;
    bAdvancing = 1;

    // The server position walks from where it is to the destination ...
    Vector3 vServerDelta;
    float fServerDistance = ComputeRegionDistanceXZ(&serverPos.place, &serverDest.place, &vServerDelta);
    SetTargetDirection(&vServerDelta);

    // ... and the owner turns towards it from its own place.
    NavPlace ownerPlace = pOwner->GetCurrentPlace();
    Vector3 vOwnerDelta;
    float fOwnerDistance = ComputeRegionDistanceXZ(&ownerPlace, &destPos.place, &vOwnerDelta);
    float fHeading = GetOwnerHeading();
    HeadingFromVector(&vOwnerDelta, &fHeading);
    TurnTowards(fHeading, 0);
    if (bLocalControl)
        g_pCGInterface->m_navDeadreckon.m_fLastSentHeading = fHeading;

    // The owner covers its (longer) way in the time the server position needs.
    if (fServerDistance >= fOwnerDistance)
    {
        fSpeedScale = 1.0f;
        return 1;
    }
    float fScale = (0.0f == fServerDistance) ? kMaxSpeedScale : fOwnerDistance / fServerDistance;
    fSpeedScale = fScale;
    if (fScale > kMaxSpeedScale)
        fSpeedScale = kMaxSpeedScale;
    return 1;
}

// 0x9E06A0
void SMovementCtl::AdjustMovementDirection()
{
    float fDistanceSq = ComputeRegionDistanceSquared(&pOwner->m_wRegionId, pOwner->m_vLocalPos,
                                                     &serverPos.place.wRegionID, serverPos.place.pos,
                                                     &vToServerPos);
    float fDistance = (float)sqrt(fDistanceSq);
    fSpeedScale = 1.0f;

    Vector3 vAim;
    if (fDistanceSq >= kCorrectionDistanceSq)
    {
        vToServerPos.y = 0.0f;
        Vector3 vToServerDir = vToServerPos;
        vToServerDir.Normalize();   // 0x410CD0
        float fAlign = Dot(vServerDir, vToServerDir);

        // Behind the owner: slow down; well ahead (within 10 degrees): speed up.
        float fScale;
        if (fAlign >= 0.0f)
            fScale = ((float)cos(kStraightAngle) >= fAlign) ? 1.0f : 1.1f;
        else
            fScale = 0.89999998f;
        fSpeedScale = fScale;

        // Aim at a point ahead of the server position: half a second of the scaled speed (the scale
        // applies twice, exact), or 1.8 times the distance when the server position is farther away.
        float fSpeed = afSpeed[bRun] * fSpeedScale;
        float fLead  = fSpeed * 0.5f * fSpeedScale;
        if (fDistance > fLead)
            fLead = fDistance * 1.8f;
        vAim.x = vToServerPos.x + vServerDir.x * fLead;
        vAim.y = vToServerPos.y + vServerDir.y * fLead;
        vAim.z = vToServerPos.z + vServerDir.z * fLead;
    }
    else
    {
        fSpeedScale = 1.0f;
        vAim = vServerDir;
    }

    vToServerPos.Normalize();   // 0x410CD0
    fCorrectDot = Dot(vServerDir, vToServerPos);
    SetDirection(&vAim);
}

// 0x9E0880
void SMovementCtl::BeginSmoothTurn()
{
    bCorrecting        = 1;
    dwCorrectTick      = pOwner->m_dwElapsedTime;
    dwCorrectCountdown = 0;
}

// 0x9E08A0
int SMovementCtl::BeginMoveWithHeading(WORD wRegion, const D3DXVECTOR3* pPos, float fHeading)
{
    if (!bLocalControl)
        BeginSmoothTurn();
    destPos.place.wRegionID = wRegion;
    byMode     = MODE_HEADING;
    bMoving    = 1;
    bAdvancing = 1;
    destPos.place.x = pPos->x;
    destPos.place.y = pPos->y;
    fSpeedScale = 1.0f;
    destPos.place.z = pPos->z;
    serverDest = destPos;
    TurnTowards(fHeading, 0);
    SetTargetHeading(fHeading);
    return 1;
}

// 0x9E0930
void SMovementCtl::SetActionFlags(BYTE byFlags)
{
    byTurnFlags |= byFlags;
    if (byTurnFlags & TURN_KEYS)
    {
        if (byMode == MODE_TO_POSITION)
            ClearMovementState();
        byMode = MODE_HEADING;
    }
}

// 0x9E0960
int SMovementCtl::AdvanceMovement(float fDistance)
{
    if (!bAdvancing)
        return 0;

    if (bCorrecting)
    {
        DWORD dwSince = pOwner->m_dwElapsedTime - dwCorrectTick;
        if (dwCorrectCountdown >= dwSince)
        {
            dwCorrectCountdown -= dwSince;
            // Stop steering once the owner has passed the server position's line (the angle grew)
            // or is within 5 units of it.
            Vector3 vToServer;
            float fDistanceSq = ComputeRegionDistanceSquared(&pOwner->m_wRegionId, pOwner->m_vLocalPos,
                                                             &serverPos.place.wRegionID, serverPos.place.pos,
                                                             &vToServer);
            vToServer.y = 0.0f;
            vToServer.Normalize();   // 0x410CD0
            float fAlign = Dot(vToServerPos, vToServer);
            if (fCorrectDot >= fAlign || fDistanceSq < kCorrectionDistanceSq)
            {
                SetHeadingImmediate(serverPos.fAngle);
                if (fDistanceSq < kCorrectionDistanceSq)
                {
                    bCorrecting = 0;
                    fSpeedScale = 1.0f;
                }
            }
        }
        else
        {
            dwCorrectCountdown = kCorrectionIntervalMs;
            AdjustMovementDirection();
        }
        dwCorrectTick = pOwner->m_dwElapsedTime;
    }

    // No navigation cell under the owner: stop.
    if (!pOwner->m_dwUnknown74)
    {
        bAdvancing = 0;
        return 0;
    }

    int bArrived = 0;
    float fStep = fSpeedScale * fDistance;
    Vector3 vToDest;
    if (byMode == MODE_TO_POSITION)
    {
        NavPlace ownerPlace = pOwner->GetCurrentPlace();
        float fRest = ComputeRegionDistanceXZ(&ownerPlace, &destPos.place, &vToDest);
        // Not in the original (fix): the owner also arrives once a step reaches or passes the
        // destination along its walking direction. The original's straight-line test alone misses
        // a destination the float-rounded path passes beside (see StepMovement and
        // docs/hotfixes/client-movement-arrival.md); the arrival then lands on the destination.
        // Only near it: a steering owner may face away from a destination that is still far.
        if (fStep >= fRest || (fRest < kArrivalPassRange && !(fStep < Dot(vToDest, vDirection))))
            bArrived = 1;
    }

    // The next place along the facing direction; the move check fills its cell. (w0A is left
    // uninitialised by the original.)
    NavPlace next;
    next.dw00      = 0;
    next.dw04      = 0;
    next.wRegionID = pOwner->m_wRegionId;
    next.w0A       = 0;
    if (bArrived)
    {
        next.x = pOwner->m_vLocalPos.x + vToDest.x;
        next.y = pOwner->m_vLocalPos.y + vDirection.y * fStep;
        next.z = pOwner->m_vLocalPos.z + vToDest.z;
    }
    else
    {
        next.x = pOwner->m_vLocalPos.x + vDirection.x * fStep;
        next.y = pOwner->m_vLocalPos.y + vDirection.y * fStep;
        next.z = pOwner->m_vLocalPos.z + vDirection.z * fStep;
    }

    // The check starts from the server position's cell, not from the owner's (exact).
    DWORD dwResult = g_pRegionManager->ResolveMove(IsDrivenByLocalPlayer(), 1, &serverPos.place, &next,
                                                   NULL, AsMoveObject(pOwner));
    if (dwResult & kMoveRefused)
    {
        bAdvancing = 0;
        return 0;
    }

    pOwner->SetWorldPosition(&next);   // slot 37
    if (bArrived)
    {
        bAdvancing = 0;
        if (!bMoving)
            byMode = MODE_NONE;
    }
    if (dwResult & kMoveCollided)
        bAdvancing = 0;
    return 1;
}

// 0x9E0C10
void SMovementCtl::UpdateMovementHeading()
{
    if (bTurning)
        TurnTowards(fTurnGoal, pOwner->m_dwElapsedTime - dwTurnTick);

    if (!HasTurnFlags())
        return;

    float fHeading = GetOwnerHeading();
    if (byTurnFlags & TURN_LEFT)
        fHeading = g_fElapsedTime * kPi + fHeading;
    else if (byTurnFlags & TURN_RIGHT)
        fHeading = fHeading - g_fElapsedTime * kPi;

    if (bLocalControl || !bCorrecting)
        SetHeadingImmediate(fHeading);
    if (!bLocalControl || !g_pCGInterface->m_navDeadreckon.m_bApproaching)
        SetTargetHeading(fHeading);
}

// 0x9E0D50
BOOL SMovementCtl::ApplyMovementPacket(const NavPlace* pPlace)
{
    serverPos.place.wRegionID = pPlace->wRegionID;
    serverPos.place.pos       = pPlace->pos;
    if (pPlace->dw00)
    {
        serverPos.place.dw04 = pPlace->dw04;
        serverPos.place.dw00 = pPlace->dw00;
    }
    else
    {
        g_pRegionManager->ResolveCell(&serverPos.place, NULL);
    }
    pOwner->SetWorldPosition(&serverPos.place);   // slot 37

    if (byMode == MODE_TO_POSITION)
    {
        StartMovementToPosition(serverPos.place.wRegionID, &serverPos.place.pos);
    }
    else if (byMode == MODE_HEADING)
    {
        float fHeading;
        if (bLocalControl)
        {
            // The local player keeps its own heading and re-sends it.
            fHeading = GetOwnerHeading();
            g_pCGInterface->m_navDeadreckon.ClearTurnSendState();
            GetInterfaceObject()->KillTimer(kInterfaceTurnTimer);   // 0x777BA0
            g_pCGInterface->m_navDeadreckon.SendHeadingIfChanged(fHeading, 1);
        }
        else
        {
            fHeading = serverPos.fAngle;
            bCorrecting = 0;
        }
        D3DXVECTOR3 vPos(serverPos.place.x, serverPos.place.y, serverPos.place.z);
        BeginMoveWithHeading(serverPos.place.wRegionID, &vPos, fHeading);
    }
    return serverPos.place.dw00 != 0;
}

// 0x9E0E60
int SMovementCtl::StepMovement()
{
    if (!bMoving)
    {
        if (byTurnFlags & (TURN_KEYS | TURN_IN_PROGRESS))
            UpdateMovementHeading();
        return 0;
    }

    UpdateMovementHeading();
    if (!serverPos.place.dw00)
    {
        bMoving = 0;
        byMode  = MODE_NONE;
        return 0;
    }

    // The character's own speed (CICharactor +0x444) wins over the walk / run speed.
    float fSpeed = (0.0f == pOwner->m_fUnknown444) ? afSpeed[bRun] * fSpeedScale : pOwner->m_fUnknown444;
    float fStep  = fSpeed * g_fElapsedTime;
    int bArrived = 0;
    // Not in the original (fix): a move to a position is computed back from the destination
    // instead of adding fStep to the last place. The original adds a small step every frame and
    // arrives only when one step reaches the remaining straight-line distance. With the large
    // absolute coordinates of a dungeon (x/z up to ~20000, float32 resolution 0.001-0.002) and a
    // high frame rate (0.1-unit steps) the float rounding of every addition has the same sign,
    // the path drifts 0.2-0.5 units beside the destination, no single step reaches it, and the
    // server position runs on until the next correction snaps the owner away and back
    // (docs/hotfixes/client-movement-arrival.md).
    Vector3 vToDest;
    float fAhead = 0.0f;
    if (byMode == MODE_TO_POSITION)
    {
        ComputeRegionDistanceXZ(&serverPos.place, &serverDest.place, &vToDest);
        fAhead = Dot(vToDest, vServerDir);   // what is left along the walking direction
        if (!(fStep < fAhead))
            bArrived = 1;
    }
    if (bArrived)
    {
        bMoving = 0;
        if (!bAdvancing)
            byMode = MODE_NONE;
    }

    // The next place along the server direction (w0A is left uninitialised by the original).
    NavPlace next;
    next.dw00      = 0;
    next.dw04      = 0;
    next.wRegionID = serverPos.place.wRegionID;
    next.w0A       = 0;
    if (byMode == MODE_TO_POSITION || bArrived)
    {
        // The destination in this place's region frame, minus what is still to walk: no error
        // accumulates, and an arrival lands exactly on the destination.
        float fLeft = bArrived ? 0.0f : fAhead - fStep;
        next.x = serverPos.place.x + vToDest.x - vServerDir.x * fLeft;
        next.y = serverPos.place.y + vServerDir.y * fStep;
        next.z = serverPos.place.z + vToDest.z - vServerDir.z * fLeft;
    }
    else
    {
        next.x = serverPos.place.x + vServerDir.x * fStep;
        next.y = serverPos.place.y + vServerDir.y * fStep;
        next.z = serverPos.place.z + vServerDir.z * fStep;
    }

    DWORD dwResult = g_pRegionManager->ResolveMove(IsDrivenByLocalPlayer(), 1, &serverPos.place, &next,
                                                   NULL, AsMoveObject(pOwner));
    if (dwResult & kMoveRefused)
    {
        bMoving = 0;
        byMode  = MODE_NONE;
        return 0;
    }

    serverPos.place = next;
    if (dwResult & kMoveCollided)
    {
        bMoving = 0;
        byMode  = MODE_NONE;
    }
    return 1;
}

// 0x9E1050
int SMovementCtl::ValidateDestinationDistance()
{
    NavPlace ownerPlace = pOwner->GetCurrentPlace();
    if (ComputeRegionDistance3D(&serverPos.place, &ownerPlace, NULL) <= kMaxServerLag)
        return 1;
    ApplyMovementPacket(&serverPos.place);
    return 0;
}

// 0x9E1090
int SMovementCtl::SetDestination(WORD wRegion, const Vector3* pPos)
{
    NavPlace place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.w0A  = 0;   // not set by the original (stack residue; ApplyMovementPacket does not read it)

    if (serverPos.place.dw00)
    {
        place.wRegionID = wRegion;
        place.pos       = *pPos;
        DWORD dwResult = g_pRegionManager->ResolveMove(IsDrivenByLocalPlayer(), 1, &serverPos.place, &place,
                                                       NULL, AsMoveObject(pOwner));
        if (!(dwResult & (kMoveRefused | kMoveCollided)))
        {
            ApplyMovementPacket(&place);
            return 1;
        }
    }

    // No cell to start from, or the check failed: snap to the requested place (the cell is resolved
    // again by ApplyMovementPacket).
    place.wRegionID = wRegion;
    place.pos       = *pPos;
    place.dw00      = 0;
    return ApplyMovementPacket(&place);
}

// 0x9E11E0
int SMovementCtl::ReconcilePosition(const WORD* pwRegion, const D3DXVECTOR3* pPos, int bKeepOnRefuse)
{
    if (!serverPos.place.dw00)
    {
        NavPlace place;
        place.dw00      = 0;
        place.dw04      = 0;
        place.wRegionID = *pwRegion;
        place.w0A       = 0;   // not set by the original (stack residue; ApplyMovementPacket does not read it)
        place.pos       = *reinterpret_cast<const Vector3*>(pPos);
        int nResult = ApplyMovementPacket(&place);
        byMode     = 0;
        bAdvancing = 0;
        bMoving    = 0;
        return nResult;
    }

    SNavPosition target;
    target.place.dw00      = 0;
    target.place.dw04      = 0;
    target.place.wRegionID = *pwRegion;
    target.place.w0A       = 0;   // stack residue in the original
    target.place.pos       = *reinterpret_cast<const Vector3*>(pPos);
    target.fAngle          = serverPos.fAngle;
    DWORD dwResult = g_pRegionManager->ResolveMove(IsDrivenByLocalPlayer(), 1, &serverPos.place, &target.place,
                                                   NULL, AsMoveObject(pOwner));
    if (bKeepOnRefuse)
    {
        if (dwResult & kMoveRefused)
            return (int)dwResult;
    }
    else if (dwResult & (kMoveRefused | kMoveCollided))
    {
        // Snap to the requested place (the cell found again by the region manager).
        target.place.wRegionID = *pwRegion;
        target.place.pos       = *reinterpret_cast<const Vector3*>(pPos);
        g_pRegionManager->ResolveCell(&target.place, NULL);
    }
    serverPos = target;

    int nResult = ValidateDestinationDistance();
    if (nResult && !bLocalControl && byMode == 2)
        BeginSmoothTurn();
    return nResult;
}

// Inlined in AdvanceMovement, StepMovement and SetDestination.
int SMovementCtl::IsDrivenByLocalPlayer() const
{
    if (pOwner->IsExactKindOf(&g_CICPlayerRuntimeClass))
        return 1;
    if (pOwner->IsExactKindOf(&g_CICCosRuntimeClass) && pOwner->GetRiderObject() == g_pLocalPlayer)
        return 1;
    return 0;
}
