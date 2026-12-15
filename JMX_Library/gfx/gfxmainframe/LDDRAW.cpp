#include "gfx/gfxmainframe/LDDRAW.h"

#include <string.h>

// 0xBABFD0. The whole object is zeroed after the base constructors and the vftable store: the
// vftable pointers of the object and of m_DibMem become 0 (CLVIDEO's constructor stores its own
// afterwards; m_DibMem is never called virtually), the base members were 0 already.
CLDDRAW::CLDDRAW()
{
    memset(this, 0, sizeof(CLDDRAW));
}

// 0xBAC000
CLDDRAW::~CLDDRAW()
{
}

// 0xBAC660 (ends in a jump to ReleaseDirectDraw)
BOOL CLDDRAW::Release()
{
    if (m_pPalette)
    {
        m_pPalette->Release();
        m_pPalette = NULL;
    }
    if (m_pOffscreen)
    {
        m_pOffscreen->Release();
        m_pOffscreen = NULL;
    }
    return ReleaseDirectDraw();
}

// 0xBAC140. Not in the original (fix): the DirectDraw object is released before its pointer is cleared (the
// original cleared it first, so it was never released and the function always returned TRUE).
BOOL CLDDRAW::ReleaseDirectDraw()
{
    if (m_pDD)
        m_pDD->SetCooperativeLevel(m_hWnd, DDSCL_NORMAL);
    LPDIRECTDRAW7 pDD = m_pDD;
    m_pDD = NULL;
    if (m_pPrimary)
        m_pPrimary->Release();
    m_pBackBuffer = NULL;
    m_pPrimary = NULL;
    if (pDD && pDD->Release() > 0)
        return FALSE;
    return TRUE;
}

// 0xBAC1C0. Not in the original (fix): the original passed the size of DDSURFACEDESC to
// IDirectDrawSurface7::Lock, which accepts the size of DDSURFACEDESC2.
BOOL CLDDRAW::Lock(SVideoLock* pLock)
{
    if (pLock->bLocked == TRUE)
        return pLock->Clear();
    if (m_pOffscreen->IsLost() == DDERR_SURFACELOST && m_pOffscreen->Restore() != DD_OK)
        return FALSE;

    DDSURFACEDESC2 ddsd;
    ddsd.dwSize = sizeof(ddsd);
    if (m_pOffscreen->Lock(NULL, &ddsd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL) != DD_OK)
        return FALSE;
    pLock->nWidth = ddsd.dwWidth;
    pLock->nPitch = ddsd.lPitch;
    pLock->bLocked = TRUE;
    pLock->nHeight = ddsd.dwHeight;
    pLock->pBits = ddsd.lpSurface;
    return TRUE;
}

// 0xBAC270
BOOL CLDDRAW::Unlock(SVideoLock* pLock)
{
    if (!pLock->bLocked)
        return pLock->Clear();
    m_pOffscreen->Unlock(NULL);
    pLock->bLocked = FALSE;
    return TRUE;
}

// 0xBAC2C0
HRESULT CLDDRAW::Flip()
{
    RECT rc;
    rc.right = m_nSurfaceWidth;
    rc.left = 0;
    rc.top = 0;
    rc.bottom = m_nSurfaceHeight;
    if (m_pPrimary->IsLost() == DDERR_SURFACELOST)
    {
        HRESULT hr = m_pPrimary->Restore();
        if (hr != DD_OK)
            return hr;
    }
    m_pBackBuffer->BltFast(0, 0, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY);
    return m_pPrimary->Flip(NULL, DDFLIP_WAIT);
}
