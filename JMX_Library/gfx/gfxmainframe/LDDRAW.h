#pragma once

// LDDRAW.h: CLDDRAW (RTTI .?AVCLDDRAW@@, base CLDIBVIDEO, vftable 0xE0950C: the scalar deleting
// destructor only; 0x17FC bytes), the full-screen 2D video level: an exclusive DirectDraw 7 mode with
// a flipping primary surface, a system-memory off-screen surface that is drawn into and blitted to
// the back buffer, and an 8-bit palette. Code in the ETime.cpp obj range (0xBABFD0..0xBAC6B0); file
// named after the class. Method and member names ours (no strings).
// Only the destructor path (Release), Lock / Unlock and Flip are reachable; the set-up functions
// (DirectDrawCreateEx 0xBAC010, the off-screen surface 0xBAC6B0, from the dead CLVIDEO::Init) and
// the palette functions (0xBAC350, 0xBAC3B0, 0xBAC480, 0xBAC570) are never called and not ported,
// so the surfaces are always NULL and m_bFullScreen false: none of these run in the client.

#include <ddraw.h>

#include "gfx/gfxmainframe/LDIBVIDEO.h"

class CLDDRAW : public CLDIBVIDEO
{
public:
    // 0xBABFD0
    CLDDRAW();
    // 0xBAC000 (scalar deleting 0xBAC640)
    virtual ~CLDDRAW();                                                         // 0

    // 0xBAC660: releases the palette and the off-screen surface, then ReleaseDirectDraw.
    BOOL Release();
    // 0xBAC140: back to the normal cooperative level, releases the primary surface; TRUE unless the
    // DirectDraw object is still referenced after its Release.
    BOOL ReleaseDirectDraw();
    // 0xBAC1C0: the off-screen surface as the locked buffer (pitch, size, bits; no DC); FALSE (and the
    // lock cleared) when already locked, FALSE when the lost surface cannot be restored or Lock fails.
    BOOL Lock(SVideoLock* pLock);
    // 0xBAC270: FALSE (and the lock cleared) when not locked.
    BOOL Unlock(SVideoLock* pLock);
    // 0xBAC2C0: restores a lost primary surface (its error returned), blits the off-screen surface to
    // the back buffer and flips (waiting).
    HRESULT Flip();

public:
    LPDIRECTDRAW7           m_pDD;              // +13D8
    LPDIRECTDRAWSURFACE7    m_pPrimary;         // +13DC flipping primary surface
    LPDIRECTDRAWSURFACE7    m_pBackBuffer;      // +13E0 its attached back buffer
    int                     m_nSurfaceWidth;    // +13E4 size of the off-screen surface
    int                     m_nSurfaceHeight;   // +13E8
    DWORD                   m_dw13EC;           // +13EC not used
    PALETTEENTRY            m_aPalette[256];    // +13F0 the palette of the (dead) palette functions
    LPDIRECTDRAWSURFACE7    m_pOffscreen;       // +17F0 system-memory surface that is drawn into
    LPDIRECTDRAWPALETTE     m_pPalette;         // +17F4
    DWORD                   m_dw17F8;           // +17F8 not used
};

C_ASSERT(sizeof(CLDDRAW) == (sizeof(void*) == 8 ? 6264 : 0x17FC));
