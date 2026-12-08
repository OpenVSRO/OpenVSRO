#pragma once

#include <windows.h>                    // DWORD, C_ASSERT
#include <stddef.h>                     // offsetof
#include <d3dx9math.h>                  // D3DXVECTOR3
#include "EngineCommon/EngineMath.h"    // Vector3

// STrajectory: the homing flight of an absorption particle (stAbsorptionParticle +0x08) and of the
// CIDecoMoveObj decorations (no RTTI; owner unresolved in the index, name ours; STrajectory.cpp).
// The pool's destructor call on it is an empty function (nullsub_13), so the record has no destructor
// of its own. The flight: dwDelay ms straight along the start velocity (state 1), then a gentle turn
// towards the target (2), then the homing (3) until the target is reached; after 2200 ms past the
// delay the flight turns straight at the target, after 3500 ms it ends there.
struct STrajectory
{
    // The states of dwState.
    enum
    {
        STATE_DONE      = 0,
        STATE_LAUNCH    = 1,    // straight along the start velocity until dwDelay
        STATE_TURN      = 2,    // turning towards the target
        STATE_HOMING    = 3,
    };

    // 0x9EAA60: no velocity, state, time or delay; speed factor 1 (the positions are left as they are).
    STrajectory();
    // 0x9EAAA0 (index InitializeTrajectory): start at *pFrom flying at *pTo: the launch direction is
    // the direction away from the target turned by fAngle (radians) and lifted by a random 0.1 .. 0.5,
    // 50 .. 74 units fast times fVelocityScale; a random delay 0 .. 799 ms and a speed factor of
    // fSpeedScale times 0.9 .. 1.3.
    void Initialize(const Vector3* pFrom, const Vector3* pTo, float fAngle, float fVelocityScale, float fSpeedScale);
    // 0x9EAC50 (index UpdateTrajectory): advance the flight by dwElapsedMs; 0 when it has ended (or
    // had already), else 1.
    int  Update(DWORD dwElapsedMs);
    // 0x9EB080 (index TranslateTrajectory): move the position and the target by *pOffset.
    void Translate(const D3DXVECTOR3* pOffset);

    Vector3 vVelocity;  // +0x00
    Vector3 vPos;       // +0x0C the current position
    Vector3 vTarget;    // +0x18 where it flies to (re-aimed every frame)
    DWORD   dwState;    // +0x24 STATE_*
    DWORD   dwElapsed;  // +0x28 ms
    DWORD   dwDelay;    // +0x2C ms before the homing starts
    float   fSpeed;     // +0x30
};
C_ASSERT(offsetof(STrajectory, vPos)    == 0x0C);
C_ASSERT(offsetof(STrajectory, vTarget) == 0x18);
C_ASSERT(offsetof(STrajectory, fSpeed)  == 0x30);
C_ASSERT(sizeof(STrajectory) == 0x34);
