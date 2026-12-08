#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof

// SEffectFade (no RTTI; name ours): the alpha fade of a decoration effect (SEffectSlot +0x10): the alpha moves
// linearly from wFrom to wTo (wFrom + fProgress * nRange) while fProgress runs from 0 to 1 at fInvDuration per
// second. A finished fade (bDone) keeps wAlpha == wTo. sizeof 0x18.
struct SEffectFade
{
    // 0xA48070: a finished fade standing at wAlpha with the duration fSeconds (below 1 ms: none, rate 1).
    void Init(WORD wAlpha, float fSeconds);
    // 0xA47D20: advance by fElapsed seconds; 0 when the fade had already finished, else 1 (also on the step
    // that finishes it).
    int Update(float fElapsed);

    WORD  wAlpha;          // +0x00 current alpha (0..255)
    WORD  wFrom;           // +0x02 start alpha
    WORD  wTo;             // +0x04 end alpha
    short nRange;          // +0x06 wTo - wFrom
    DWORD bDone;           // +0x08 nonzero once wTo is reached
    float fProgress;       // +0x0C 0..1
    float fDuration;       // +0x10 seconds (0 without a fade time)
    float fInvDuration;    // +0x14 1 / fDuration (1 without a fade time)
};

C_ASSERT(sizeof(SEffectFade) == 0x18);
C_ASSERT(offsetof(SEffectFade, wFrom)        == 0x02);
C_ASSERT(offsetof(SEffectFade, wTo)          == 0x04);
C_ASSERT(offsetof(SEffectFade, nRange)       == 0x06);
C_ASSERT(offsetof(SEffectFade, bDone)        == 0x08);
C_ASSERT(offsetof(SEffectFade, fProgress)    == 0x0C);
C_ASSERT(offsetof(SEffectFade, fDuration)    == 0x10);
C_ASSERT(offsetof(SEffectFade, fInvDuration) == 0x14);
