#pragma once

// LDibMem.h: CLDibMem (RTTI .?AVCLDibMem@@, vftable 0xE09514: the scalar deleting destructor only;
// 0x2C bytes), the GDI frame buffer of the old 2D video classes: a top-down DIB section selected
// into a memory DC, with a 256-entry logical palette and DIB colour table, palette fades and a
// blit to a window DC. Members of CLDIBVIDEO (+0x13AC) and CLVIDEO (+0x17FC). Code in the
// ETime.cpp obj range (0xBAC780..0xBAD1B0); file named after the class. Method and member names
// ours (no strings). Create is only called from the dead CLVIDEO::Init: the client's one video
// object (g_LVideo, LVIDEO.h) is constructed and destroyed, but never initialized.

#include <windows.h>

#include "gfx/gfxmainframe/VideoLock.h"

class CLDibMem
{
public:
    // 0xBAC780
    CLDibMem();
    // 0xBACF20 (scalar deleting 0xBAD1B0)
    virtual ~CLDibMem();                                                        // 0

    // 0xBAC7B0: deletes the palette, the bitmap and the DC and frees the palette buffers.
    void Release();
    // 0xBACF50: a top-down DIB section of nWidth x nHeight x nBitCount compatible with hWnd's DC,
    // and the palette buffers. nBackBuffers / bFullScreen (the CLVIDEO::Init arguments of the
    // DirectDraw path) are not used.
    BOOL Create(HWND hWnd, int nWidth, int nHeight, int nBitCount, int nBackBuffers,
                bool bFullScreen);
    // 0xBAC820: the 256 entries of pEntries become the logical palette (recreated) and the DIB
    // colour table.
    BOOL SetPalette(const PALETTEENTRY* pEntries);
    // 0xBAC9D0: selects and realizes the palette in hDC; RealizePalette's result.
    UINT Realize(HDC hDC);
    // 0xBAC9F0: pEntries into the palette and the colour table (the stored copy is unchanged),
    // then realized in hDC; nothing without a palette. nStart / nCount are not used.
    void UpdatePalette(int nStart, int nCount, PALETTEENTRY* pEntries, HDC hDC);
    // 0xBACB30: Realize, then the whole image to (0, 0) of hDC.
    BOOL Draw(HDC hDC);
    // 0xBACB70: the DIB as the locked buffer; FALSE (and the lock cleared) when already locked.
    BOOL Lock(SVideoLock* pLock);
    // 0xBACBC0 (the object is not used): FALSE (and the lock cleared) when not locked.
    BOOL Unlock(SVideoLock* pLock);
    // 0xBACBF0: nSteps + 1 frames from the stored palette down to black, drawn to hDC ~30 ms apart.
    void FadeOut(HDC hDC, int nSteps);
    // 0xBACD20: pEntries becomes the stored palette; nSteps + 1 frames from black up to it, drawn
    // to hDC ~30 ms apart (nSteps < 0: palette only, no drawing, one step; 0: one step).
    void FadeIn(HDC hDC, const PALETTEENTRY* pEntries, int nSteps);

public:
    HBITMAP         m_hBitmap;          // +04 the DIB section
    HDC             m_hDC;              // +08 memory DC it is selected into
    HPALETTE        m_hPalette;         // +0C
    LOGPALETTE*     m_pLogPalette;      // +10 0x408-byte buffer (256 entries)
    RGBQUAD*        m_pColorTable;      // +14 256 entries
    int             m_nWidth;           // +18
    int             m_nHeight;          // +1C
    int             m_nPitch;           // +20 bytes per row (0 for other depths than 8/16/24/32)
    void*           m_pBits;            // +24
    BOOL            m_bCreated;         // +28
};

C_ASSERT(sizeof(CLDibMem) == (sizeof(void*) == 8 ? 80 : 0x2C));
