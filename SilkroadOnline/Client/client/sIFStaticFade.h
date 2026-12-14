#pragma once

#include <windows.h>
#include <stddef.h>
#include "sFadeBase.h"

class CIFWnd;

// sIFStaticFade (RTTI .?AUsIFStaticFade@@, struct; vftable 0xD83114 with three slots). Derives from
// sFadeBase (+0) and fades an interface static window in, holds it and fades it out along the base's
// timeline; when the timeline ends the window is destroyed. CGScript keeps the running fades in its
// m_lstStaticFades (S_TextureFade) and deletes a finished one. sizeof 0x18.
struct sIFStaticFade : public sFadeBase
{
    // 0x507230: the base timeline, then Reset.
    sIFStaticFade();
    // 0x5048F0: non-virtual (resets the vptr, then ~sFadeBase).
    ~sIFStaticFade();

    // slot 0 (0x504900): zero the timeline (sFadeBase::ResetTimings) and forget the window.
    virtual int ResetTimings();
    // slot 1 (0x504910): the timeline ended: destroy the window (CGWnd::DestroyWnd) and forget it.
    virtual void OnFinished();
    // slot 2 (0x504930): advance the timeline by nDeltaMs and set the window's alpha (fade in, 255 while
    // held, fade out); at the end OnFinished runs and 0 is returned. 0 without a window.
    virtual int Update(int nDeltaMs);

    CIFWnd* m_pStatic;        // +0x14 the faded window (a CIFStatic)
};

C_ASSERT(offsetof(sIFStaticFade, m_pStatic) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(sizeof(sIFStaticFade) == (sizeof(void*) == 8 ? 32 : 0x18));
