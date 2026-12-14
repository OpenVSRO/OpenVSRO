#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_Lighting (RTTI .?AVSC_Lighting@@): the S_Lighting command of a CGScript:
// `S_Lighting <seconds> <alpha> <red> <green> <blue> <mode> [<fade in> <hold> <fade out>]`: a full-screen
// colour overlay (sSLightingTime) for the time: mode 0 fades out, 1 fades in, 2 holds, 3 runs the fade
// timeline (whole seconds).
// Parsed by CGScript::Parse_S_Lighting (0x50A9D0),
// run by CGScript::Process_S_Lighting (0x514260). sizeof 0x24.
class SC_Lighting : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x5065F0; everything 0
    SC_Lighting()
        : m_fDurationSec(0.0f)
        , m_byAlpha(0)
        , m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
        , m_byMode(0)
        , m_fFadeInSec(0.0f)
        , m_fHoldSec(0.0f)
        , m_fFadeOutSec(0.0f)
    {
    }

    float m_fDurationSec;                   // +0x0C
    BYTE m_byAlpha;                         // +0x10
    BYTE m_byRed;                           // +0x11
    BYTE m_byGreen;                         // +0x12
    BYTE m_byBlue;                          // +0x13
    BYTE m_byMode;                          // +0x14 sSLightingTime::MODE_*
    BYTE abyPad15[3];                       // +0x15
    float m_fFadeInSec;                     // +0x18 mode 3
    float m_fHoldSec;                       // +0x1C
    float m_fFadeOutSec;                    // +0x20
};

C_ASSERT(offsetof(SC_Lighting, m_fDurationSec) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_Lighting, m_byAlpha) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_Lighting, m_byRed) == (sizeof(void*) == 8 ? 29 : 0x11));
C_ASSERT(offsetof(SC_Lighting, m_byGreen) == (sizeof(void*) == 8 ? 30 : 0x12));
C_ASSERT(offsetof(SC_Lighting, m_byBlue) == (sizeof(void*) == 8 ? 31 : 0x13));
C_ASSERT(offsetof(SC_Lighting, m_byMode) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_Lighting, m_fFadeInSec) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_Lighting, m_fHoldSec) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SC_Lighting, m_fFadeOutSec) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(sizeof(SC_Lighting) == (sizeof(void*) == 8 ? 48 : 0x24));
