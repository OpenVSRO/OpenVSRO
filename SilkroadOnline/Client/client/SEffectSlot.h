#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include <d3dx9math.h>    // D3DXMATRIX
#include "SEffectFade.h"
#include "IEasyFxEffect.h"

class ICompoundObj;
struct SSkillEffectTarget;

// SEffectSlot (no RTTI; name ours): one engine effect of a decoration with its alpha fade: the first 0x28
// bytes of SActiveEffect, and the element of its child effect vector (SActiveEffect::pChildren). sizeof 0x28.
struct SEffectSlot
{
    // 0xA48D40 (inline in most callers): an opaque, finished fade; the other fields stay unset.
    SEffectSlot();

    // 0xA480E0: fade the effect in over wMilliseconds (from alpha 0); without a time it stands at 255 at once.
    // The effect's alpha (slot 9) is set to the start value.
    void FadeIn(WORD wMilliseconds);
    // 0xA48190: fade the effect out over wMilliseconds (from alpha 255); nothing without a time. Returns 1.
    int FadeOut(WORD wMilliseconds);

    IEasyFxEffect*      pEffect;      // +0x00 the running effect (NULL once released)
    ICompoundObj*             pModel;       // +0x04 SActiveEffect: a model effect (CIDecoStopObj: its .bsr
                                            //       model) or the model the child effects are placed on
    DWORD                     dwEntityId;   // +0x08 SActiveEffect: an entity the effect owns (removed with it)
    const SSkillEffectTarget* pTarget;      // +0x0C the node / offset the effect follows (NULL: none)
    SEffectFade               fade;         // +0x10
};

C_ASSERT(sizeof(SEffectSlot) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(SEffectSlot, pModel) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SEffectSlot, dwEntityId) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SEffectSlot, pTarget) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SEffectSlot, fade) == (sizeof(void*) == 8 ? 32 : 0x10));

// 0xA47EE0 (free, cdecl): the world transform of an effect on pModel at pTarget: the model's transform, moved
// to the model node pTarget->pName (keeping the node's rotation only with KIND_KEEP_NODE_ROTATION) and by the
// rotated offset pTarget->pOffset. *pTransform is overwritten.
void ComputeAttachedEffectTransform(ICompoundObj* pModel, const SSkillEffectTarget* pTarget,
                                    D3DXMATRIX* pTransform);
