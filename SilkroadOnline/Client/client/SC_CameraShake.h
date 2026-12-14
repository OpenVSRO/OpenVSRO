#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_CameraShake (RTTI .?AVSC_CameraShake@@): the S_CameraShake command of a CGScript:
// `S_CameraShake <axis> <amplitude> <duration ms> <interval ms>`: shake the script camera
// (SScriptCameraShake; timer 1 ends it after the duration, timer 2 moves it every interval).
// Parsed by CGScript::Parse_S_CameraShake (0x50B460),
// run by CGScript::Process_S_CameraShake (0x5070F0). sizeof 0x1C.
class SC_CameraShake : public CScriptCommandBase
{
public:
    // 0x5037F0 (inline); scalar deleting destructor 0x5064F0
    SC_CameraShake()
        : m_nAxis(0)
        , m_nAmplitude(0)
        , m_dwDurationMs(0)
        , m_dwIntervalMs(0)
    {
    }

    int m_nAxis;                            // +0x0C SScriptCameraShake::nAxis
    int m_nAmplitude;                       // +0x10
    DWORD m_dwDurationMs;                   // +0x14
    DWORD m_dwIntervalMs;                   // +0x18
};

C_ASSERT(offsetof(SC_CameraShake, m_nAxis) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_CameraShake, m_nAmplitude) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_CameraShake, m_dwDurationMs) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_CameraShake, m_dwIntervalMs) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(sizeof(SC_CameraShake) == (sizeof(void*) == 8 ? 40 : 0x1C));
