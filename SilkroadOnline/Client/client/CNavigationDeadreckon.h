#pragma once

#include <windows.h>
#include <stddef.h>                     // offsetof
#include "NavMesh_new/RegionID.h"       // NavPlace
#include "EngineCommon/EngineMath.h"    // Vector3

class CICharactor;
struct SNavMoveCommand;

// CNavigationDeadreckon (no RTTI; the index names it after its source, NavigationDeadreckon.cpp): the
// sender of the local character's movement packets. One instance is a member of the game interface
// (CGInterface +0x6AC, constructed and destroyed with it). It keeps the destination of a pending move
// (the mouse click, a target to approach), sends it when the server position drifts from it, turns the
// heading into 0x7023 / 0x7024 packets (0x70C5 for a COS), and steers the local character towards its
// server position while it walks along a heading (ComputeApproachDirection).
//
// The local character is g_pLocalMovementOwner (0xEEF5F0); its controller is CICharactor::m_movement.
// vftable 0xDE47F4: 1 slot (the scalar deleting destructor 0x9EB240). sizeof 0x50 (the next member of
// CGInterface is at +0x6FC).
class CNavigationDeadreckon
{
public:
    // 0x9EB200
    CNavigationDeadreckon();
    // 0x9EB110 (slot 0: scalar deleting 0x9EB240)
    virtual ~CNavigationDeadreckon();

    // 0x9EB120 (index ClearPendingTarget): forget the pending move and the target. Returns 0.
    int ClearPendingTarget();
    // 0x9EB130 (inlined): hold the next movement packet back for 500 ms.
    void SetSendDelay() { m_dwSendDelay = 500; }
    // 0x9EB160 (inlined): the approach of ComputeApproachDirection ends.
    void ClearTurnSendState() { m_bApproaching = 0; }
    // 0x9EB180 (inlined): forget the pending move.
    void ClearPendingMovement() { m_bPendingMove = 0; }

    // 0x9EB140 (index CanSendMovement, cdecl): pCharactor is in no state that blocks movement
    // packets (m_wActiveStates & 0x2476).
    static BOOL CanSendMovement(CICharactor* pCharactor);

    // 0x9EB2A0 (index ShouldSendDestination): the destination (*pwRegion, *pPos) differs enough from
    // where the local character goes (25 units still; while walking 100 units or 5 degrees) - else, for
    // a close turn, the walk is restarted locally and the destination resent later (m_bResendPending).
    int ShouldSendDestination(const WORD* pwRegion, const Vector3* pPos);
    // 0x9EB3A0 (index HasSignificantMovementChange): the server position is not yet within 100 units
    // of its destination and turns by more than 5 degrees towards the local destination.
    BOOL HasSignificantMovementChange();
    // 0x9EB470 (`retn 8`): send the heading packet (0x7024, a COS 0x70C5 kind 4) when fHeading differs
    // from the last sent heading by more than a degree (bForce) or 45 degrees.
    int SendHeadingIfChanged(float fHeading, int bForce);
    // 0x9EB6E0: send the local character's heading (0x7023, a COS 0x70C5 kind 3).
    int SendCurrentHeading();
    // 0x9EB8E0 (index ComputeApproachDirection): while the local character walks along a heading,
    // steer it towards its server position (speed scale 0.9 / 1.0 / 1.1); 1 when it approaches.
    int ComputeApproachDirection();
    // 0x9EBB90 (`retn 4`): a released movement key: bit 0 the heading is sent; the turn bits 0x30
    // are cleared (and the heading sent).
    int ClearMovementFlags(BYTE byFlags);
    // 0x9EBD10 (`retn 4`): send pCommand (0x7021, a COS 0x70C5 kind 1).
    int SendMoveCommand(const SNavMoveCommand* pCommand);
    // 0x9EBEC0 (`retn 8`): send the heading fHeading as a move command (not while a turn state walks
    // along a heading, unless bForce).
    int SendHeading(float fHeading, int bForce);
    // 0x9EBF40 (`retn 4`): a pressed movement key: bit 0 the heading; the turn bits 0x10 / 0x20.
    int SetMovementFlags(BYTE byFlags);
    // 0x9EC080: send the pending destination: as an action request (0x7074, with m_dwPendingAction)
    // or as a move command.
    int SendPendingDestination();
    // 0x9EC240 (`retn 4`): send the pending move when the server position does not already go there
    // (bForce, or ShouldSendDestination).
    int FlushPendingMovement(int bForce);
    // 0x9EC380: per frame: the send delay, the resend, the pending move, the approached target
    // (selected when the walk ends) and the steering of a walk along a heading.
    void Update();
    // 0x9EC570 (`retn 8`): move to (*pwRegion, *pPos) unless an NPC stands within 20 units of it; the
    // selection marker goes there.
    void MoveToPosition(const WORD* pwRegion, const Vector3* pPos);
    // 0x9EC660 (`retn 0Ch`): move to (*pwRegion, *pPos) and send the action dwAction there.
    int MoveToPositionWithAction(const WORD* pwRegion, const Vector3* pPos, DWORD dwAction);
    // 0x9EC6B0 (`retn 10h`): approach the object dwGID to a random distance in [fMinDistance,
    // fMaxDistance] when it is farther than fMaxDistance; byKind / dwGID are selected on arrival.
    void ApproachTarget(DWORD dwGID, float fMinDistance, float fMaxDistance, BYTE byKind);

public:
    NavPlace m_place;               // +0x04 the pending destination (region +0x0C, position +0x10)
    BYTE     m_bPendingMove;        // +0x1C a move waits for FlushPendingMovement
    BYTE     abyPad1D[3];
    DWORD    m_dwTargetGID;         // +0x20 the target of ApproachTarget (selected on arrival)
    BYTE     m_byTargetKind;        // +0x24 its selection kind (CGInterface::SelectTargetByKind)
    BYTE     abyPad25[3];
    DWORD    m_bTargetMoving;       // +0x28 the walk to the target has started
    DWORD    m_bResendPending;      // +0x2C ShouldSendDestination restarted the walk locally
    float    m_fApproachDot;        // +0x30 cos between the approach and the walking direction
    Vector3  m_vApproachDir;        // +0x34 the local character -> server position (normalised)
    float    m_fLastSentHeading;    // +0x40 SMovementCtl::BeginMoveToPosition also sets it
    DWORD    m_bApproaching;        // +0x44 ComputeApproachDirection steers (SMovementCtl::
                                    //       UpdateMovementHeading then keeps the target heading)
    DWORD    m_dwSendDelay;         // +0x48 ms until movement packets may be sent again
    DWORD    m_dwPendingAction;     // +0x4C the action of MoveToPositionWithAction (0: none)
};

C_ASSERT(sizeof(CNavigationDeadreckon) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(offsetof(CNavigationDeadreckon, m_place) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CNavigationDeadreckon, m_bPendingMove) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CNavigationDeadreckon, m_dwTargetGID) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(CNavigationDeadreckon, m_byTargetKind) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(CNavigationDeadreckon, m_bTargetMoving) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(offsetof(CNavigationDeadreckon, m_bResendPending) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(CNavigationDeadreckon, m_fApproachDot) == (sizeof(void*) == 8 ? 60 : 0x30));
C_ASSERT(offsetof(CNavigationDeadreckon, m_vApproachDir) == (sizeof(void*) == 8 ? 64 : 0x34));
C_ASSERT(offsetof(CNavigationDeadreckon, m_fLastSentHeading) == (sizeof(void*) == 8 ? 76 : 0x40));
C_ASSERT(offsetof(CNavigationDeadreckon, m_bApproaching) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(CNavigationDeadreckon, m_dwSendDelay) == (sizeof(void*) == 8 ? 84 : 0x48));
C_ASSERT(offsetof(CNavigationDeadreckon, m_dwPendingAction) == (sizeof(void*) == 8 ? 88 : 0x4C));
