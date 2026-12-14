#pragma once

#include <windows.h>
#include <stddef.h>

struct SGFXCamera;

// CCameraSlid (RTTI .?AVCCameraSlid@@, vftable 0x00D8193C). Root class, no base. One virtual slot
// (the scalar deleting destructor). Only the lifecycle members are in this batch (G85); the complete
// object size is not proven (the highest write is one byte at +0x28, so the extent is at least 0x29),
// so sizeof is NOT asserted. It turns the camera towards a target yaw / pitch over a number of steps
// (SetTurnTargetYawPitch).
class CCameraSlid
{
public:
    // 0x004DE880: install the vftable and zero the lifecycle fields (three floats via x87 fldz).
    CCameraSlid();

    // 0x004DEAC0 (retn 0x20): the yaw towards (fToX, fToZ) from (fFromX, fFromZ) becomes the target yaw
    // (wrapped to 0..2pi, the camera yaw is wrapped too), fTargetPitch the target pitch; for each of
    // them that differs from the camera's angle the step per tick is the signed shortest angle divided
    // by m_dwStepUnit * 5, times dwDuration, and its bit is set in m_byTurnFlags. The y coordinates are
    // not used. Always TRUE.
    bool SetTurnTargetYawPitch(float fFromX, float fFromY, float fFromZ, float fToX, float fToY,
                               float fToZ, float fTargetPitch, DWORD dwDuration);
    // 0x004DEDD0 (index UpdateTranslation): one step of the turn: the pitch (flag 1) and the yaw (flag 2)
    // move by their steps, or onto the target when it is closer than a step (the flag clears).
    // m_bTurning = any flag left, which is also returned.
    bool UpdateTurn();
    // 0x004DE7C0: reset the vftable only (no field cleanup, no free).
    virtual ~CCameraSlid();

public:
    BYTE  m_bTurning;           // +0x04  a turn is running (SetTurnTargetYawPitch .. UpdateTurn); ctor sets 0
    BYTE  m_pad05[3];           // +0x05  untouched by the lifecycle bodies
    SGFXCamera* m_pCamera;      // +0x08  the camera it moves (CGInterface::OnCreate: the game camera); ctor sets 0
    float m_fTargetPitch;       // +0x0C  target camera pitch
    float m_fTargetYaw;         // +0x10  target camera yaw (0..2pi)
    BYTE  m_pad14[4];           // +0x14  untouched by the bodies seen so far
    float m_fPitchStep;         // +0x18  ctor sets 0.0; pitch change per tick (flag 1)
    float m_fYawStep;           // +0x1C  ctor sets 0.0; yaw change per tick (flag 2)
    float m_float20;            // +0x20  ctor sets 0.0
    float m_fDistance;          // +0x24  the camera distance kept while turning (CGInterface::TurnCameraToTarget)
    BYTE  m_byTurnFlags;        // +0x28  ctor sets 0 (proves the object reaches +0x29); 1 pitch turning, 2 yaw turning
    BYTE  m_pad29[3];           // +0x29
    DWORD m_dwStepUnit;         // +0x2C  steps per tick unit (the divisor is m_dwStepUnit * 5)
};

C_ASSERT(offsetof(CCameraSlid, m_bTurning) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CCameraSlid, m_pCamera) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CCameraSlid, m_fTargetPitch) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CCameraSlid, m_fTargetYaw) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(CCameraSlid, m_fPitchStep) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(CCameraSlid, m_fYawStep) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CCameraSlid, m_float20) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(CCameraSlid, m_byTurnFlags) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(offsetof(CCameraSlid, m_dwStepUnit) == (sizeof(void*) == 8 ? 56 : 0x2C));

// 0x004DE7D0 (stdcall): the signed angle from *pFrom to *pTo along the shorter arc. Moves a whole turn
// of 2pi into *pTo (above +pi) or *pFrom (below -pi) first, so both stay near each other.
float __stdcall NormalizeAngleDelta(float* pFrom, float* pTo);
