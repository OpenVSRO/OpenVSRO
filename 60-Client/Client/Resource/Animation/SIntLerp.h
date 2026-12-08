#pragma once

#include <windows.h>    // BOOL, C_ASSERT
#include <stddef.h>     // offsetof

// SIntLerp: an integer value moving linearly from nStart to nEnd while fT runs from 0 to 1 at fRate
// per second. Used by CICPlayer's fade (m_fade, the model alpha 0..255) and CGWeatherManager::Update
// (0xA427C0). The owner of 0x9D4E80 is this record (no RTTI; ICPlayer.cpp module).
struct SIntLerp
{
    int   nValue;       // +0x00 the current value
    int   nStart;       // +0x04
    int   nEnd;         // +0x08
    int   nRange;       // +0x0C nEnd - nStart
    BOOL  bDone;        // +0x10 nValue reached nEnd
    float fT;           // +0x14 0 .. 1
    float fUnknown18;   // +0x18 not read by Update (CICPlayer sets 0.5)
    float fRate;        // +0x1C fT per second

    // 0x9D4E80: advance fT by fRate * fElapsed and recompute nValue; 0 when already done.
    int Update(float fElapsed);
};
C_ASSERT(offsetof(SIntLerp, bDone) == 0x10);
C_ASSERT(offsetof(SIntLerp, fRate) == 0x1C);
C_ASSERT(sizeof(SIntLerp) == 0x20);
