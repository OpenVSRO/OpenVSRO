#pragma once

#include <windows.h>
#include <stddef.h>

// sFadeBase (RTTI .?AUsFadeBase@@, struct; type descriptor 0xEAF07C, primary vftable 0xD830FC with
// three slots). Root struct, no base. It holds a fade timeline as four 32-bit time values after the
// vptr and computes fade-in / fade-out alpha and the current phase from them. sSLightingTime and
// sIFStaticFade derive from it (their state is their own, not part of this base). Proven extent 0x14.
struct sFadeBase
{
    // vftable slot 0: zero all four timings. slot 1: empty "finished" hook. slot 2: default update,
    // returns 1 and ignores its argument. The destructor is NON-virtual (it only resets the vptr).
    virtual int ResetTimings();                 // slot 0  (0x504710)
    virtual void OnFinished();                  // slot 1  (nullsub 0x504720)
    virtual int Update(int deltaTime);          // slot 2  (0x504730) - returns 1, ignores deltaTime

    sFadeBase();                                // 0x507200 - installs vptr, then ResetTimings
    ~sFadeBase();                               // 0x504700 - resets vptr only (non-virtual)

    // 0x504740: fade-in alpha. 0x5047B0: fade-out alpha. 0x504820: current phase (0..3).
    char GetFadeInAlpha();
    char GetFadeOutAlpha();
    int  GetPhase();

    // vptr occupies +0x00.
    int m_currentTime;        // +0x04 - current position on the timeline
    int m_fadeInDuration;     // +0x08
    int m_holdDuration;       // +0x0C
    int m_fadeOutDuration;    // +0x10
};

C_ASSERT(offsetof(sFadeBase, m_currentTime) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(sFadeBase, m_fadeInDuration) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(sFadeBase, m_holdDuration) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(sFadeBase, m_fadeOutDuration) == (sizeof(void*) == 8 ? 20 : 0x10));
// Proven minimum extent is 0x14 (vptr + four DWORDs); no trailing field is proven.
C_ASSERT(sizeof(sFadeBase) == (sizeof(void*) == 8 ? 24 : 0x14));
