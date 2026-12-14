#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LVector
#include "SEffectSlot.h"

struct SSkillEffectPhase;

// SActiveEffect (no RTTI; name ours): one running engine effect of a decoration with its alpha fade (the
// SEffectSlot part) and the child effects that follow its model: the 0x3C-byte element of the effect list of
// CIDecoDamageEffect (+0x54) and CIDecoSkill (+0x90), and CIDecoStopObj's single effect (+0xE4); a list node is
// 0x44 bytes. The fields after the slot are named by the functions that use them.
struct SActiveEffect : public SEffectSlot
{
    // 0xA481F0: pick the random value (in the entry's [wColumn12, wColumn14)) and fade in over
    // the entry's wColumn0A milliseconds.
    void StartRandomizedFade();
    // 0xA48690: fade this effect and every child out over the entry's wColumn0A milliseconds. Returns 0.
    int FadeOutAll();
    // 0xA48700: stop the looping of every child effect (effect slot 4 with 0).
    void StopChildEffects();
    // 0xA48760: advance every child: its fade (alpha to the effect; a finished fade releases the effect),
    // its placement on pModel (at its target) and the effect itself (an effect that reports the end is
    // dropped). Nonzero while a child effect still runs.
    int UpdateChildEffects();
    // 0xA48890: draw every child effect (effect slot 1).
    void RenderChildEffects();
    // 0xA488F0: remove the owned entity, release every child effect and free the child vector.
    void ClearChildEffects();
    // 0xA4BC60: create the (empty) child vector when there is none.
    void EnsureChildStorage();

    const SSkillEffectPhase*    pPhase;         // +0x28 the skill effect entry (fade time wColumn0A, start delay
                                                //       range wColumn12 / wColumn14)
    WORD                        w2C;            // +0x2C
    WORD                        wRandomValue;   // +0x2E StartRandomizedFade: the random value (CIDecoMoveObj: its speed per second)
    BYTE                        byFlag30;       // +0x30 0 (CIDecoDamageEffect); 1 (CIDecoStopObj)
    BYTE                        abyPad31[3];    // +0x31
    float                       fHeightOffset;  // +0x34 added to the placed height (CIDecoSkill::
                                                //       UpdateAttachedEffectTransform); 0 everywhere
    LVector<SEffectSlot>::Type* pChildren;      // +0x38 the child effects (heap vector; NULL when none)
};

C_ASSERT(sizeof(LVector<SEffectSlot>::Type) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(SActiveEffect) == (sizeof(void*) == 8 ? 88 : 0x3C));
C_ASSERT(offsetof(SActiveEffect, pPhase) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(SActiveEffect, w2C) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SActiveEffect, wRandomValue) == (sizeof(void*) == 8 ? 66 : 0x2E));
C_ASSERT(offsetof(SActiveEffect, byFlag30) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(SActiveEffect, fHeightOffset) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(offsetof(SActiveEffect, pChildren) == (sizeof(void*) == 8 ? 80 : 0x38));
