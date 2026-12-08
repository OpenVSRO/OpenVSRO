// CNavigationDeadreckon.cpp (D:\vss-od\Silkroad\Client\client\NavigationDeadreckon.cpp): the sender of
// the local character's movement packets (see CNavigationDeadreckon.h).
#include "CNavigationDeadreckon.h"
#include <math.h>                       // fabs, sqrt, cos
#include <stdlib.h>                     // rand
#include "SNavMoveCommand.h"
#include "Client/Net/MsgStreamBuffer.h"            // CMsgStreamBuffer
#include "Client/CGame.h"                      // BeginNetRequest / SendNetMessage
#include "Client/Interface/CGInterface.h"                // g_pCGInterface
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/Character/CICNonuser.h"
#include "Client/Object/Character/CICNPC.h"                     // g_CICNPCRuntimeClass
#include "Client/Object/Character/CICPlayer.h"                  // g_CICPlayerRuntimeClass
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/CIODecal.h"
#include "SMovementCtl.h"               // g_pLocalMovementOwner
#include "gfxmainframe/Time/FrameTime.h" // g_dwElapsedTime
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)


namespace
{
    const WORD  OPCODE_MOVE             = 0x7021;   // the local player's move command
    const WORD  OPCODE_HEADING          = 0x7023;   // the local player's heading
    const WORD  OPCODE_HEADING_CHANGE   = 0x7024;   // the local player's changed heading
    const WORD  OPCODE_PLAYER_ACTION    = 0x7074;   // an action at a position
    const WORD  OPCODE_COS_COMMAND      = 0x70C5;   // a COS: its id, the command kind, the command
    const BYTE  COS_COMMAND_MOVE        = 1;
    const BYTE  COS_COMMAND_HEADING     = 3;
    const BYTE  COS_COMMAND_HEADING_CHANGE = 4;
    const BYTE  ACTION_REQUEST          = 1;        // request 0x7074 {1, 4, action, 2, region, x, y, z}
    const BYTE  ACTION_KIND             = 4;
    const BYTE  ACTION_TARGET_POSITION  = 2;

    const WORD  MOVEMENT_BLOCKING_STATES = 0x2476;  // CICharactor::m_wActiveStates
    const WORD  STATE_TURNING           = 0x0200;   // SendHeading: a turn state
    const DWORD SEND_DELAY_MS           = 500;
    const DWORD TIMER_INTERFACE_TURN    = 7;        // CGInterface timer (0x777B90 / 0x777BA0)
    const DWORD TIMER_INTERFACE_TURN_MS = 500;
    const BYTE  MOVE_KEY_HEADING        = 0x01;     // SetMovementFlags / ClearMovementFlags bits
    const BYTE  MOVE_KEY_TURN_LEFT      = 0x10;
    const BYTE  MOVE_KEY_TURN_RIGHT     = 0x20;
    const BYTE  MOVE_KEY_TURNS          = 0x30;

    const float CLOSE_DISTANCE_SQ       = 25.0f;    // 5 units
    const float FAR_DISTANCE_SQ         = 10000.0f; // 100 units
    const float NPC_BLOCK_DISTANCE_SQ   = 400.0f;   // 20 units
    const float SMALL_ANGLE             = 0.08726646f;        // 5 degrees
    const float ONE_DEGREE              = 0.017453292f;
    const float QUARTER_TURN            = 0.7853981852531433f;  // 45 degrees
    const float APPROACH_ANGLE          = 0.1745329201221466f;  // 10 degrees
    const float XZ_EPSILON              = 0.001f;

    typedef CClassLink<CICNonuser> NonuserLink;

    // The CICNonuser whose list entry is pLink.
    CICNonuser* NonuserFromLink(NonuserLink* pLink)
    {
        return reinterpret_cast<CICNonuser*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICNonuser, m_nonuserLink));
    }

    // The local character's controller.
    SMovementCtl* LocalMovement()
    {
        return &g_pLocalMovementOwner->m_movement;
    }

    // The position of pObject as the distance helpers take it.
    const float* PositionOf(CIObject* pObject)
    {
        return pObject->m_vLocalPos;
    }
}

// 0x9EB200
CNavigationDeadreckon::CNavigationDeadreckon()
{
    m_place.dw04 = 0;
    m_place.dw00 = 0;
    m_place.z = 0.0f;
    m_place.y = 0.0f;
    m_place.x = 0.0f;
    m_place.wRegionID = 0;
    m_fLastSentHeading = 0.0f;
    m_fApproachDot = 0.0f;
    m_bPendingMove = 0;
    m_dwTargetGID = 0;
    m_bResendPending = 0;
    m_bTargetMoving = 0;
    m_byTargetKind = 0;
    m_bApproaching = 0;
    m_dwSendDelay = 0;
    m_dwPendingAction = 0;
    // (+0x0E and the approach direction are left as they are.)
}

// 0x9EB110
CNavigationDeadreckon::~CNavigationDeadreckon()
{
}

// 0x9EB120
int CNavigationDeadreckon::ClearPendingTarget()
{
    m_bPendingMove = 0;
    m_dwTargetGID = 0;
    return 0;
}

// 0x9EB140
BOOL CNavigationDeadreckon::CanSendMovement(CICharactor* pCharactor)
{
    return (pCharactor->m_wActiveStates & MOVEMENT_BLOCKING_STATES) == 0;
}

// 0x9EB2A0
int CNavigationDeadreckon::ShouldSendDestination(const WORD* pwRegion, const Vector3* pPos)
{
    m_bResendPending = 0;
    CICharactor* pOwner = g_pLocalMovementOwner;
    SMovementCtl* pMove = LocalMovement();
    Vector3 vToDest;
    const float fDistSq = ComputeRegionDistanceSquared(&pOwner->m_wRegionId, PositionOf(pOwner), pwRegion, *pPos, &vToDest);
    if ( !pMove->bAdvancing )
        return fDistSq >= CLOSE_DISTANCE_SQ;
    if ( fDistSq < FAR_DISTANCE_SQ )
        return 1;
    Vector3 vToWalkDest;
    if ( ComputeRegionDistanceSquared(&pOwner->m_wRegionId, PositionOf(pOwner), &pMove->destPos.place.wRegionID,
                                      pMove->destPos.place.pos, &vToWalkDest) < FAR_DISTANCE_SQ )
        return 1;
    vToDest.y = 0.0f;
    vToWalkDest.y = 0.0f;
    if ( Vector3::Angle(&vToWalkDest, &vToDest) > SMALL_ANGLE )
        return 1;
    // A far destination close in direction: the walk turns locally, the packet follows later.
    m_bResendPending = 1;
    pMove->StartMovementToPosition(*pwRegion, pPos);
    return 0;
}

// 0x9EB3A0
BOOL CNavigationDeadreckon::HasSignificantMovementChange()
{
    SMovementCtl* pMove = LocalMovement();
    Vector3 vToServerDest;
    if ( ComputeRegionDistanceSquared(&pMove->serverPos.place.wRegionID, pMove->serverPos.place.pos,
                                      &pMove->serverDest.place.wRegionID, pMove->serverDest.place.pos,
                                      &vToServerDest) < FAR_DISTANCE_SQ )
        return TRUE;
    Vector3 vToDest;
    ComputeRegionDistanceSquared(&pMove->serverPos.place.wRegionID, pMove->serverPos.place.pos,
                                 &pMove->destPos.place.wRegionID, pMove->destPos.place.pos, &vToDest);
    vToDest.y = 0.0f;
    vToServerDest.y = 0.0f;
    return Vector3::Angle(&vToDest, &vToServerDest) > SMALL_ANGLE;
}

// 0x9EB470
int CNavigationDeadreckon::SendHeadingIfChanged(float fHeading, int bForce)
{
    if ( m_dwSendDelay || !CanSendMovement(g_pLocalMovementOwner) )
        return 0;
    const float fDiff = (float)fabs(m_fLastSentHeading - fHeading);
    if ( bForce ? fDiff < ONE_DEGREE : fDiff < QUARTER_TURN )
        return 1;
    WORD wAngle = SNavMoveCommand::AngleToWord(AngleMinusHalfPiNormalized(fHeading));
    if ( g_pLocalMovementOwner->IsKindOf(&g_CICPlayerRuntimeClass) )
    {
        if ( BeginNetRequest(OPCODE_HEADING_CHANGE, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_HEADING_CHANGE);
            msg << wAngle;
            SendNetMessage(&msg);
        }
    }
    else if ( BeginNetRequest(OPCODE_COS_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_COS_COMMAND);
        msg << g_pLocalMovementOwner->m_dwGID << COS_COMMAND_HEADING_CHANGE << wAngle;
        SendNetMessage(&msg);
    }
    m_fLastSentHeading = fHeading;
    return 1;
}

// 0x9EB6E0
int CNavigationDeadreckon::SendCurrentHeading()
{
    if ( m_dwSendDelay || !CanSendMovement(g_pLocalMovementOwner) )
        return 0;
    WORD wAngle = SNavMoveCommand::AngleToWord(AngleMinusHalfPiNormalized(g_pLocalMovementOwner->m_fYaw));
    if ( g_pLocalMovementOwner->IsKindOf(&g_CICPlayerRuntimeClass) )
    {
        if ( BeginNetRequest(OPCODE_HEADING, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_HEADING);
            msg << wAngle;
            SendNetMessage(&msg);
        }
    }
    else if ( BeginNetRequest(OPCODE_COS_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_COS_COMMAND);
        msg << g_pLocalMovementOwner->m_dwGID << COS_COMMAND_HEADING << wAngle;
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x9EB8E0
int CNavigationDeadreckon::ComputeApproachDirection()
{
    CICharactor* pOwner = g_pLocalMovementOwner;
    SMovementCtl* pMove = LocalMovement();
    m_bApproaching = 0;
    if ( pMove->byMode != SMovementCtl::MODE_HEADING )
        return 0;
    const float fDistSq = ComputeRegionDistanceSquared(&pOwner->m_wRegionId, PositionOf(pOwner),
                                                       &pMove->serverPos.place.wRegionID, pMove->serverPos.place.pos,
                                                       &m_vApproachDir);
    const float fDist = (float)sqrt(fDistSq);
    Vector3 vSteer;
    if ( fDistSq >= CLOSE_DISTANCE_SQ )
    {
        // In the XZ plane: the walking direction, the server position and the approach direction.
        const float fOwnerX = pOwner->m_vLocalPos.x;
        const float fOwnerZ = pOwner->m_vLocalPos.z;
        Vector3 vWalk;
        vWalk.x = pMove->vDirection.x;
        vWalk.y = 0.0f;
        vWalk.z = pMove->vDirection.z;
        m_vApproachDir.y = 0.0f;
        vWalk.Normalize();
        Vector3 vServer;
        vServer.x = m_vApproachDir.x + fOwnerX;
        vServer.y = m_vApproachDir.y + 0.0f;
        vServer.z = m_vApproachDir.z + fOwnerZ;
        m_vApproachDir.Normalize();
        m_fApproachDot = m_vApproachDir.z * vWalk.z + m_vApproachDir.x * vWalk.x + m_vApproachDir.y * vWalk.y;
        const float fDot = vWalk.x * m_vApproachDir.x + vWalk.y * m_vApproachDir.y + vWalk.z * m_vApproachDir.z;
        // Behind: slower; nearly ahead (within 10 degrees): faster.
        float fScale = 1.0f;
        if ( fDot < 0.0f )
            fScale = 0.89999998f;
        else if ( (float)cos(APPROACH_ANGLE) < fDot )
            fScale = 1.1f;
        pMove->fSpeedScale = fScale;
        const float fSpeed = pMove->afSpeed[pMove->bRun] * fScale;
        double dLead = (float)(fScale * (fSpeed * 500.0 / 1000.0));
        if ( fDist > dLead )
            dLead = (float)(fDist * 1.799999952316284);
        // Aim at the point dLead ahead of the walk, seen from the server position.
        vSteer.x = (float)(vWalk.x * dLead) + fOwnerX - vServer.x;
        vSteer.y = (float)(vWalk.y * dLead) + 0.0f - vServer.y;
        vSteer.z = (float)(vWalk.z * dLead) + fOwnerZ - vServer.z;
        vSteer.Normalize();
        m_bApproaching = 1;
    }
    if ( !m_bApproaching )
    {
        vSteer = pMove->vDirection;
        pMove->fSpeedScale = 1.0f;
    }
    pMove->SetTargetDirection(&vSteer);
    SendHeadingIfChanged(pMove->serverPos.fAngle, 1);
    return m_bApproaching;
}

// 0x9EBB90
int CNavigationDeadreckon::ClearMovementFlags(BYTE byFlags)
{
    int nResult = 0;
    if ( byFlags & MOVE_KEY_HEADING )
        nResult = SendCurrentHeading();
    if ( byFlags & MOVE_KEY_TURNS )
    {
        const int nSent = SendHeadingIfChanged(g_pLocalMovementOwner->m_fYaw, 1);
        LocalMovement()->ClearMovementFlags(g_pLocalMovementOwner->m_fYaw, MOVE_KEY_TURNS, 1);
        return nSent;
    }
    return nResult;
}

// 0x9EBD10
int CNavigationDeadreckon::SendMoveCommand(const SNavMoveCommand* pCommand)
{
    if ( m_dwSendDelay || !CanSendMovement(g_pLocalMovementOwner) )
        return 0;
    if ( g_pLocalMovementOwner->IsKindOf(&g_CICPlayerRuntimeClass) )
    {
        if ( BeginNetRequest(OPCODE_MOVE, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_MOVE);
            pCommand->Serialize(&msg, 0);
            SendNetMessage(&msg);
        }
    }
    else if ( BeginNetRequest(OPCODE_COS_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_COS_COMMAND);
        msg << g_pLocalMovementOwner->m_dwGID << COS_COMMAND_MOVE;
        pCommand->Serialize(&msg, 0);
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x9EBEC0
int CNavigationDeadreckon::SendHeading(float fHeading, int bForce)
{
    SNavMoveCommand command;
    command.bToPosition = 0;
    command.nX = 0;
    command.nY = 0;
    command.nZ = 0;
    command.byHeadingKind = 1;
    command.fHeading = AngleMinusHalfPiNormalized(fHeading);
    if ( !bForce && (g_pLocalMovementOwner->m_wActiveStates & STATE_TURNING)
         && g_pLocalMovementOwner->m_movement.byMode == SMovementCtl::MODE_HEADING )
        return 1;
    return SendMoveCommand(&command);
}

// 0x9EBF40
int CNavigationDeadreckon::SetMovementFlags(BYTE byFlags)
{
    SMovementCtl* pMove = LocalMovement();
    int nResult = 0;
    if ( byFlags & MOVE_KEY_HEADING )
        nResult = SendHeading(g_pLocalMovementOwner->m_fYaw, 0);
    if ( pMove->byMode == SMovementCtl::MODE_TO_POSITION )
        return nResult;
    if ( byFlags & MOVE_KEY_TURN_LEFT )
    {
        nResult = m_bApproaching ? 1 : SendHeadingIfChanged(g_pLocalMovementOwner->m_fYaw, 0);
        pMove->SetActionFlags(MOVE_KEY_TURN_LEFT);
    }
    if ( !(byFlags & MOVE_KEY_TURN_RIGHT) )
        return nResult;
    if ( m_bApproaching )
    {
        pMove->SetActionFlags(MOVE_KEY_TURN_RIGHT);
        return 1;
    }
    const int nSent = SendHeadingIfChanged(g_pLocalMovementOwner->m_fYaw, 0);
    pMove->SetActionFlags(MOVE_KEY_TURN_RIGHT);
    return nSent;
}

// 0x9EC080
int CNavigationDeadreckon::SendPendingDestination()
{
    if ( m_dwPendingAction )
    {
        g_pCGInterface->SetActionFlag(1);
        const int nX = (int)m_place.x;
        const int nY = (int)m_place.y;
        const int nZ = (int)m_place.z;
        if ( BeginNetRequest(OPCODE_PLAYER_ACTION, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_PLAYER_ACTION);
            msg << ACTION_REQUEST << ACTION_KIND << m_dwPendingAction << ACTION_TARGET_POSITION
                << m_place.wRegionID << nX << nY << nZ;
            SendNetMessage(&msg);
        }
        m_dwPendingAction = 0;
        return 1;
    }
    SNavMoveCommand command;
    command.bToPosition = 1;
    command.byHeadingKind = 1;
    command.wRegion = m_place.wRegionID;
    command.nX = (int)m_place.x;
    command.nY = (int)m_place.y;
    command.nZ = (int)m_place.z;
    command.fHeading = 0.0f;   // (not written for a position; the original leaves it unset)
    return SendMoveCommand(&command);
}

// 0x9EC240
int CNavigationDeadreckon::FlushPendingMovement(int bForce)
{
    if ( m_dwSendDelay || !CanSendMovement(g_pLocalMovementOwner) )
        return 0;
    SMovementCtl* pMove = LocalMovement();
    Vector3 vToWalkDest;
    Vector3 vToPending;
    const float fToWalkDest = ComputeRegionDistanceXZ(&pMove->serverPos.place, &pMove->destPos.place, &vToWalkDest);
    const float fToPending = ComputeRegionDistanceXZ(&pMove->serverPos.place, &m_place, &vToPending);
    if ( fToWalkDest >= XZ_EPSILON && fToPending <= XZ_EPSILON )
    {
        // The server position already stands on the pending destination.
        ClearPendingMovement();
        return 0;
    }
    int nSent = 0;
    if ( bForce || ShouldSendDestination(&m_place.wRegionID, &m_place.pos) )
        nSent = SendPendingDestination();
    m_bPendingMove = 0;
    return nSent;
}

// 0x9EC380
void CNavigationDeadreckon::Update()
{
    if ( m_dwSendDelay )
        m_dwSendDelay = (m_dwSendDelay <= g_dwElapsedTime) ? 0 : m_dwSendDelay - g_dwElapsedTime;
    if ( !g_pLocalMovementOwner )
        return;
    CICharactor* pOwner = g_pLocalMovementOwner;
    SMovementCtl* pMove = LocalMovement();
    if ( m_bResendPending && HasSignificantMovementChange() )
    {
        SendPendingDestination();
        m_bResendPending = 0;
    }
    if ( m_bPendingMove )
        FlushPendingMovement(0);
    if ( m_dwTargetGID )
    {
        // The approached target is selected once the walk to it has ended.
        if ( m_bTargetMoving )
        {
            if ( !pMove->bAdvancing && !pMove->bMoving )
            {
                g_pCGInterface->SelectTargetByKind(m_byTargetKind, m_dwTargetGID);
                m_byTargetKind = 0;
                m_dwTargetGID = 0;
                m_bTargetMoving = 0;
            }
        }
        else if ( pMove->bAdvancing )
        {
            m_bTargetMoving = 1;
        }
    }
    if ( pMove->byMode != SMovementCtl::MODE_HEADING || !pMove->bAdvancing )
        return;
    Vector3 vToServer;
    const float fDistSq = ComputeRegionDistanceSquared(&pOwner->m_wRegionId, PositionOf(pOwner),
                                                       &pMove->serverPos.place.wRegionID, pMove->serverPos.place.pos,
                                                       &vToServer);
    if ( m_bApproaching )
    {
        vToServer.y = 0.0f;
        vToServer.Normalize();
        const float fDot = m_vApproachDir.y * vToServer.y + m_vApproachDir.x * vToServer.x + m_vApproachDir.z * vToServer.z;
        if ( m_fApproachDot >= fDot || fDistSq < CLOSE_DISTANCE_SQ )
        {
            // Caught up (or passed): the heading of the character becomes the server's again.
            pMove->SetTargetHeading(pOwner->m_fYaw);
            SendHeadingIfChanged(pOwner->m_fYaw, 1);
            if ( fDistSq < CLOSE_DISTANCE_SQ )
            {
                pMove->fSpeedScale = 1.0f;
                m_bApproaching = 0;
                g_pCGInterface->KillTimer(TIMER_INTERFACE_TURN);                         // inline 0x777BA0
            }
        }
    }
    else if ( fDistSq > CLOSE_DISTANCE_SQ && ComputeApproachDirection() )
    {
        g_pCGInterface->AddTimer(TIMER_INTERFACE_TURN, TIMER_INTERFACE_TURN_MS);         // inline 0x777B90
    }
    if ( !m_bApproaching && pMove->HasTurnFlags() )
        SendHeadingIfChanged(pOwner->m_fYaw, 0);
}

// 0x9EC570
void CNavigationDeadreckon::MoveToPosition(const WORD* pwRegion, const Vector3* pPos)
{
    if ( !g_pLocalMovementOwner )
        return;
    // A visible NPC standing within 20 units of the destination blocks the move.
    for ( NonuserLink* pLink = NonuserLink::IterFirst(); pLink; pLink = NonuserLink::IterNext() )
    {
        CICNonuser* pNonuser = NonuserFromLink(pLink);
        if ( !pNonuser )
            continue;
        if ( pNonuser->IsKindOf(&g_CICNPCRuntimeClass)
             && ComputeRegionDistanceSquared(pwRegion, *pPos, &pNonuser->m_wRegionId, PositionOf(pNonuser), NULL) < NPC_BLOCK_DISTANCE_SQ
             && pNonuser->m_fScale != 0.0f )
            return;
    }
    m_bApproaching = 0;
    m_place.wRegionID = *pwRegion;
    m_place.pos = *pPos;
    m_bPendingMove = 1;
    m_dwTargetGID = 0;
    FlushPendingMovement(0);
    g_pCGInterface->m_pSelectionDecal->SetPosition(*pwRegion, reinterpret_cast<const D3DXVECTOR3*>(pPos));
}

// 0x9EC660
int CNavigationDeadreckon::MoveToPositionWithAction(const WORD* pwRegion, const Vector3* pPos, DWORD dwAction)
{
    if ( !g_pLocalMovementOwner )
        return 0;
    m_dwPendingAction = dwAction;
    m_bApproaching = 0;
    m_place.wRegionID = *pwRegion;
    m_place.pos = *pPos;
    m_bPendingMove = 1;
    m_dwTargetGID = 0;
    return FlushPendingMovement(1);
}

// 0x9EC6B0
void CNavigationDeadreckon::ApproachTarget(DWORD dwGID, float fMinDistance, float fMaxDistance, BYTE byKind)
{
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwGID);
    if ( !pTarget )
        return;
    m_bApproaching = 0;
    m_bPendingMove = 1;
    Vector3 vToOwner;
    if ( fMaxDistance * fMaxDistance > ComputeRegionDistanceSquared(&pTarget->m_wRegionId, PositionOf(pTarget),
                                                                    &g_pLocalMovementOwner->m_wRegionId,
                                                                    PositionOf(g_pLocalMovementOwner), &vToOwner) )
        return;
    // A random distance in [fMinDistance, fMaxDistance] from the target, on the local character's side.
    const float fDistance = (float)(fMinDistance + (fMaxDistance - fMinDistance) * ((double)rand() / 32767.0));
    vToOwner.Normalize();
    m_place.x = pTarget->m_vLocalPos.x + vToOwner.x * fDistance;
    m_place.y = pTarget->m_vLocalPos.y + vToOwner.y * fDistance;
    m_place.z = pTarget->m_vLocalPos.z + vToOwner.z * fDistance;
    m_place.wRegionID = pTarget->m_wRegionId;
    m_byTargetKind = byKind;
    m_dwTargetGID = dwGID;
    FlushPendingMovement(0);
    g_pCGInterface->m_pSelectionDecal->SetPosition(m_place.wRegionID, reinterpret_cast<const D3DXVECTOR3*>(&m_place.pos));
}
