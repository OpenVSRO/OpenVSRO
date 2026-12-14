#pragma once

#include <windows.h>
#include <stddef.h>
#include "sFadeBase.h"
#include "SScriptLetterbox.h"   // SScriptLetterbox::SVertex (the same pre-transformed vertex)

// sSLightingTime (RTTI .?AUsSLightingTime@@, struct; vftable 0xD831A4 with three slots). Derives from
// sFadeBase (+0): a full-screen colour overlay of a CGScript (S_Lighting), kept in CGScript::m_lstLightings
// and drawn by CGScript::RenderLighting as one triangle fan until its time runs out. MODE_FADE_OUT /
// MODE_FADE_IN ramp the alpha over dwDurationMs, MODE_HOLD keeps it, MODE_TIMELINE runs the sFadeBase
// timeline (Update). Allocated with a plain operator new (0x90 bytes). sizeof 0x90.
struct sSLightingTime : public sFadeBase
{
    // byMode
    enum
    {
        MODE_FADE_OUT = 0,
        MODE_FADE_IN  = 1,
        MODE_HOLD     = 2,
        MODE_TIMELINE = 3,
    };

    // 0x507210: the base timeline, then ResetTimings.
    sSLightingTime();

    // slot 0 (0x504860): zero the timeline (sFadeBase::ResetTimings), the colour, the mode and the vertices.
    virtual int ResetTimings();
    // slot 2 (0x504890): advance the timeline by nDeltaMs and set the alpha (fade in, 255 while held, fade
    // out); at the end OnFinished runs and 0 is returned.
    virtual int Update(int nDeltaMs);

    DWORD dwDurationMs;                   // +0x14 the overlay time (the timeline position is m_currentTime)
    BYTE  byAlpha;                        // +0x18
    BYTE  byRed;                          // +0x19
    BYTE  byGreen;                        // +0x1A
    BYTE  byBlue;                         // +0x1B
    BYTE  byMode;                         // +0x1C MODE_*
    BYTE  abyPad1D[3];
    SScriptLetterbox::SVertex aVertices[4];   // +0x20 the screen quad (RenderLighting fills it)
};

C_ASSERT(offsetof(sSLightingTime, dwDurationMs) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(sSLightingTime, byAlpha) == (sizeof(void*) == 8 ? 28 : 0x18));
C_ASSERT(offsetof(sSLightingTime, byMode) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(sSLightingTime, aVertices) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(sizeof(sSLightingTime) == (sizeof(void*) == 8 ? 152 : 0x90));
