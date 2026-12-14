#pragma once

#include <windows.h>
#include <stddef.h>                    // offsetof
#include <d3dx9math.h>                 // D3DXVECTOR3
#include "EngineCommon/EngineMath.h"   // Vector3
#include "SNavPosition.h"

class CICharactor;

// SMovementCtl (0xC0, no RTTI; name ours): the movement controller of a character. It is a member of
// CICharactor at +0x668 (constructed by 0x9E0CD0 inside CICharactor's ctor, bound to its owner by
// Initialize 0x9DFFD0), not a member of CIGIDObject. The global 0xEEF5F0 is not this struct: it is
// the owner pointer that SetActive publishes for the locally controlled character (FR19's
// "EEF5F0+0x668" is that character's controller). Sibling of the CNavigationDeadreckon logic.
//
// Two positions move:
// - the server position (serverPos): where the server says the character is. StepMovement advances it
//   every frame along vServerDir (towards serverDest in MODE_TO_POSITION) through the region manager's
//   move check; ApplyMovementPacket / SetDestination snap it.
// - the owner itself (the character's CIObject place): AdvanceMovement walks it along vDirection
//   (towards destPos in MODE_TO_POSITION). A remote character moving along a heading steers towards
//   the server position every 500 ms (bCorrecting, AdjustMovementDirection).
// Turning: TurnTowards turns the owner at 3*PI rad/s; held turn keys (TURN_LEFT / TURN_RIGHT) turn it
// at PI rad/s (UpdateMovementHeading).
struct SMovementCtl
{
    // byMode
    enum
    {
        MODE_NONE        = 0,
        MODE_TO_POSITION = 1,   // move to destPos / serverDest
        MODE_HEADING     = 2,   // move along a heading until stopped
    };
    // Bits of byTurnFlags.
    enum
    {
        TURN_IN_PROGRESS = 0x01,   // TurnTowards has not reached its goal yet
        TURN_LEFT        = 0x10,   // a turn key is held: heading + PI rad/s
        TURN_RIGHT       = 0x20,   // a turn key is held: heading - PI rad/s
        TURN_KEYS        = TURN_LEFT | TURN_RIGHT,
    };

    // 0x9E0CD0: zero the three position blocks, the rotation state and the flags; speed scale 1.0.
    SMovementCtl();

    // 0x9DFFD0: bind to the owner and clear the run flag, mode, turn flags, advancing and moving
    // flags. Returns 0.
    int Initialize(CICharactor* pOwner);
    // 0x9E0000: mark the controller as the locally driven one; when set, publish the owner as the
    // local mover (0xEEF5F0).
    void SetActive(int bActive);
    // 0x9E0020: the owner's yaw (CIObject +0x8C).
    float GetOwnerHeading() const;
    // 0x9E0040 (`retn 4`): store the advancing flag (the walk/run state StateEnterWalkRunMotion sets it).
    void SetPendingAction(DWORD dwAdvancing) { bAdvancing = dwAdvancing; }
    // 0x9E0050: turn the owner to fHeading at once (owner angle, facing direction); ends a turn.
    void SetHeadingImmediate(float fHeading);
    // 0x9E0090: the heading of the server position: serverPos.fAngle and vServerDir.
    void SetTargetHeading(float fHeading);
    // 0x9E00C0 (inlined by most callers; `retn 10h`): store the speed of the motion (0 walk, 1 run).
    // The two trailing arguments are not read.
    void SetSpeed(int nMotion, float fSpeed, float fUnused1, float fUnused2) { afSpeed[nMotion] = fSpeed; }
    // 0x9E00D0: stop: clear the moving flag, the advancing flag and the mode. Returns 0.
    int ClearMovementState();
    // 0x9E00F0 (`retn 0Ch`; the first two arguments are not read): stop. A remote character also ends
    // its correction and turns owner and server position to fHeading.
    void ResetMovement(int nUnused1, int nUnused2, float fHeading);
    // 0x9E0150: clear the advancing flag.
    void ClearPendingAction() { bAdvancing = 0; }
    // 0x9E0160 (`retn 0Ch`): clear the turn bits byMask; turn the server position (and with
    // bApplyToOwner the owner) to fHeading.
    void ClearMovementFlags(float fHeading, BYTE byMask, int bApplyToOwner);
    // 0x9E01A0: a turn key is held.
    BOOL HasTurnFlags() const { return (byTurnFlags & TURN_KEYS) != 0; }
    // 0x9E0290: face along pDir (normalised); the owner's angle follows. Ends a turn.
    void SetDirection(const Vector3* pDir);
    // 0x9E02F0 (`retn 8`): turn the owner towards fGoal by the turn of dwElapsedMs at 3*PI rad/s;
    // snaps to fGoal when the rest is smaller than that step.
    void TurnTowards(float fGoal, DWORD dwElapsedMs);
    // 0x9E0470: the direction of the server position (normalised); serverPos.fAngle follows.
    void SetTargetDirection(const Vector3* pDir);
    // 0x9E04B0 (`retn 8`): the owner walks to pDest in wRegion (MODE_TO_POSITION), facing it at once.
    // Returns 1.
    int StartMovementToPosition(WORD wRegion, const Vector3* pDest);
    // 0x9E0550 (`retn 8`): start moving to pDest in region wRegion: owner and server position. The
    // owner gets a speed scale (at most 3) to arrive together with the server position. Returns 1.
    int BeginMoveToPosition(WORD wRegion, const D3DXVECTOR3* pDest);
    // 0x9E06A0: steer a remote owner towards the server position (speed scale 0.9 / 1.0 / 1.1).
    void AdjustMovementDirection();
    // 0x9E0880: start the 500 ms steering of a remote owner towards the server position.
    void BeginSmoothTurn();
    // 0x9E08A0 (`retn 0Ch`): start moving from pPos (region wRegion) along the heading fHeading
    // (MODE_HEADING). Returns 1.
    int BeginMoveWithHeading(WORD wRegion, const D3DXVECTOR3* pPos, float fHeading);
    // 0x9E0930 (`retn 4`): set turn bits; a turn key ends a move to a position (MODE_HEADING).
    void SetActionFlags(BYTE byFlags);
    // 0x9E0960 (`retn 4`): walk the owner by fDistance (times the speed scale) along vDirection.
    // 0 when not advancing, without a cell or refused by the move check; else 1.
    int AdvanceMovement(float fDistance);
    // 0x9E0C10: continue a turn and apply held turn keys.
    void UpdateMovementHeading();
    // 0x9E0D50 (`retn 4`): snap the server position (and the owner) to pPlace, then restart the
    // current mode from there. TRUE when the place has a navigation cell.
    BOOL ApplyMovementPacket(const NavPlace* pPlace);
    // 0x9E0E60: advance the server position by one frame. 0 when not moving or blocked, else 1.
    int StepMovement();
    // 0x9E1050: 1 when the server position is within 50 units of the owner; otherwise snap the owner
    // to it (ApplyMovementPacket) and 0.
    int ValidateDestinationDistance();
    // 0x9E1090 (`retn 8`): move the server position to pPos in wRegion through the move check, or
    // snap it there when the check refuses or collides. 1 when the check passed, else the result of
    // ApplyMovementPacket.
    int SetDestination(WORD wRegion, const Vector3* pPos);
    // 0x9E11E0 (`retn 0Ch`, index ReconcilePosition): a position packet: without a server cell the
    // server position snaps to *pPos of region *pwRegion and stops. Otherwise it moves there through the
    // move check (a refused or colliding move snaps, unless bKeepOnRefuse, where a refusal leaves it
    // alone); a remote owner far from it is snapped, a near one in MODE 2 steers towards it.
    int ReconcilePosition(const WORD* pwRegion, const D3DXVECTOR3* pPos, int bKeepOnRefuse);

    CICharactor*  pOwner;              // +0x00 Initialize
    float         afSpeed[2];          // +0x04 walk / run speed (SetSpeed)
    DWORD         bLocalControl;       // +0x0C SetActive: the local player's character
    DWORD         bRun;                // +0x10 0 walk, 1 run (index into afSpeed)
    SNavPosition  destPos;             // +0x14 the owner's destination (MODE_TO_POSITION)
    SNavPosition  serverDest;          // +0x30 the server position's destination (copy of destPos)
    SNavPosition  serverPos;           // +0x4C the server position; its fAngle is the target heading
    Vector3       vDirection;          // +0x68 the owner's facing / walking direction
    Vector3       vServerDir;          // +0x74 the server position's walking direction
    BYTE          byMode;              // +0x80 MODE_*
    BYTE          abyPad81[3];         // +0x81
    DWORD         bMoving;             // +0x84 the server position moves (StepMovement)
    BYTE          byTurnFlags;         // +0x88 TURN_*
    BYTE          abyPad89[3];         // +0x89
    float         fSpeedScale;         // +0x8C 1.0 after construction (at most 3.0)
    float         fUnknown90;          // +0x90 0 after construction; no reader here
    BYTE          bCorrecting;         // +0x94 a remote owner steers towards the server position
    BYTE          abyPad95[3];         // +0x95
    DWORD         dwCorrectTick;       // +0x98 owner clock (CIEntity +0x3C) of the last correction step
    DWORD         dwCorrectCountdown;  // +0x9C ms until the next AdjustMovementDirection
    DWORD         dwTurnTick;          // +0xA0 owner clock of the last TurnTowards step
    BYTE          bTurning;            // +0xA4 TurnTowards in progress
    BYTE          abyPadA5[3];         // +0xA5
    float         fTurnGoal;           // +0xA8 the heading TurnTowards turns to
    DWORD         bAdvancing;          // +0xAC the owner walks (AdvanceMovement)
    float         fCorrectDot;         // +0xB0 cos of the angle between vServerDir and vToServerPos
    Vector3       vToServerPos;        // +0xB4 owner -> server position (normalised after a correction)

private:
    // Inlined three times: the region manager's move check treats the local player and the COS the
    // local player rides as player-controlled.
    int IsDrivenByLocalPlayer() const;
};

// The owner of the locally driven controller (SetActive), i.e. the local character.
extern CICharactor* g_pLocalMovementOwner;   // 0x00EEF5F0

C_ASSERT(sizeof(Vector3) == 0x0C);
C_ASSERT(sizeof(SMovementCtl) == (sizeof(void*) == 8 ? 232 : 0xC0));
C_ASSERT(offsetof(SMovementCtl, afSpeed) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SMovementCtl, bLocalControl) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SMovementCtl, bRun) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(SMovementCtl, destPos) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(SMovementCtl, serverDest) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(offsetof(SMovementCtl, serverPos) == (sizeof(void*) == 8 ? 104 : 0x4C));
C_ASSERT(offsetof(SMovementCtl, vDirection) == (sizeof(void*) == 8 ? 144 : 0x68));
C_ASSERT(offsetof(SMovementCtl, vServerDir) == (sizeof(void*) == 8 ? 156 : 0x74));
C_ASSERT(offsetof(SMovementCtl, byMode) == (sizeof(void*) == 8 ? 168 : 0x80));
C_ASSERT(offsetof(SMovementCtl, bMoving) == (sizeof(void*) == 8 ? 172 : 0x84));
C_ASSERT(offsetof(SMovementCtl, byTurnFlags) == (sizeof(void*) == 8 ? 176 : 0x88));
C_ASSERT(offsetof(SMovementCtl, fSpeedScale) == (sizeof(void*) == 8 ? 180 : 0x8C));
C_ASSERT(offsetof(SMovementCtl, fUnknown90) == (sizeof(void*) == 8 ? 184 : 0x90));
C_ASSERT(offsetof(SMovementCtl, bCorrecting) == (sizeof(void*) == 8 ? 188 : 0x94));
C_ASSERT(offsetof(SMovementCtl, dwCorrectTick) == (sizeof(void*) == 8 ? 192 : 0x98));
C_ASSERT(offsetof(SMovementCtl, dwCorrectCountdown) == (sizeof(void*) == 8 ? 196 : 0x9C));
C_ASSERT(offsetof(SMovementCtl, dwTurnTick) == (sizeof(void*) == 8 ? 200 : 0xA0));
C_ASSERT(offsetof(SMovementCtl, bTurning) == (sizeof(void*) == 8 ? 204 : 0xA4));
C_ASSERT(offsetof(SMovementCtl, fTurnGoal) == (sizeof(void*) == 8 ? 208 : 0xA8));
C_ASSERT(offsetof(SMovementCtl, bAdvancing) == (sizeof(void*) == 8 ? 212 : 0xAC));
C_ASSERT(offsetof(SMovementCtl, fCorrectDot) == (sizeof(void*) == 8 ? 216 : 0xB0));
C_ASSERT(offsetof(SMovementCtl, vToServerPos) == (sizeof(void*) == 8 ? 220 : 0xB4));
