#pragma once

#include <windows.h>
#include <stddef.h>

// SScriptCameraShake: the camera shake of a CGScript (+0x19C; no RTTI, name ours; S_CameraShake). While
// bActive, CGScript's timer 2 advances it (UpdateCameraShake 0x504A00) and Update adds the offsets to the
// script camera's look-at point. sizeof 0x1C.
struct SScriptCameraShake
{
    // 0x507250 (the constructor) / 0x5049E0 (index ResetShakeOffsets): everything 0.
    SScriptCameraShake() { Reset(); }
    void Reset()
    {
        bActive = 0;
        nAxis = 0;
        nAmplitude = 0;
        dwDurationMs = 0;
        dwIntervalMs = 0;
        fOffsetX = 0.0f;
        fOffsetY = 0.0f;
    }

    // 0x504A00 (index UpdateCameraShake): the amplitude decays by the share of the duration dwDeltaMs is
    // (it stays at least 1), then new random offsets within +- amplitude hundredths on the shake's axes.
    void Update(DWORD dwDeltaMs);

    DWORD bActive;        // +0x00
    int   nAxis;          // +0x04 S_CameraShake: 0 both, 1 y only, 2 x only (UpdateCameraShake)
    int   nAmplitude;     // +0x08 the offset range in hundredths; decays with the elapsed time
    DWORD dwDurationMs;   // +0x0C timer 1 ends the shake after it
    DWORD dwIntervalMs;   // +0x10 timer 2 moves the camera every interval
    float fOffsetX;       // +0x14 added to the look-at x / y every frame
    float fOffsetY;       // +0x18
};

C_ASSERT(offsetof(SScriptCameraShake, fOffsetX) == 0x14);
C_ASSERT(sizeof(SScriptCameraShake) == 0x1C);
