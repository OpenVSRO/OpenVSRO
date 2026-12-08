#include "LDDRAW.h"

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

// 0xBAC140. BUG(CL-0930): m_pDD is cleared before its Release, so the DirectDraw object is never
// released and the function always returns TRUE.
BOOL CLDDRAW::ReleaseDirectDraw()
{
    if (m_pDD)
        m_pDD->SetCooperativeLevel(m_hWnd, DDSCL_NORMAL);
    m_pDD = NULL;
    if (m_pPrimary)
        m_pPrimary->Release();
    m_pBackBuffer = NULL;
    m_pPrimary = NULL;
    if (m_pDD && m_pDD->Release() > 0)
        return FALSE;
    return TRUE;
}

// 0xBAC1C0. BUG(CL-0931): the DDSURFACEDESC2 is passed with dwSize = sizeof(DDSURFACEDESC) (0x6C
// instead of 0x7C), which IDirectDrawSurface7::Lock rejects: the full-screen lock always fails.
BOOL CLDDRAW::Lock(SVideoLock* pLock)
{
    if (pLock->bLocked == TRUE)
        return pLock->Clear();
    if (m_pOffscreen->IsLost() == DDERR_SURFACELOST && m_pOffscreen->Restore() != DD_OK)
        return FALSE;

    DDSURFACEDESC2 ddsd;
    ddsd.dwSize = sizeof(DDSURFACEDESC);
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
