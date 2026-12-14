#pragma once

// LBaseVideo.h: CLBaseVideo (RTTI .?AVCLBaseVideo@@, vftable 0xE09524: the scalar deleting
// destructor only; 0x13A4 bytes), the root of the old 2D video classes CLBaseVideo -> CLDIBVIDEO ->
// CLDDRAW -> CLVIDEO. It holds the lock description, the window and mode of CLVIDEO::Init and GDI
// font slots. Code in LBaseVideo.cpp (0xBAD1F0..0xBAD470). Member names ours (no strings).
// The client has one CLVIDEO object (g_LVideo, LVIDEO.h); its Init 0xBABAB0 is never called, so
// m_bInit stays false and the video calls of CGFXMainFrame return at once. The members only that
// dead code sets are kept for the layout.

#include <windows.h>

#include "gfx/gfxmainframe/VideoLock.h"
#include "gfx/gfxmainframe/VideoFont.h"
#include "gfx/gfxmainframe/VideoFontResource.h"

class CLBaseVideo
{
public:
    // 0xBAD3F0
    CLBaseVideo();
    // 0xBAD1F0 (scalar deleting 0xBAD470): deletes the created fonts and removes the added font
    // files (the flag stays set when RemoveFontResourceA fails).
    virtual ~CLBaseVideo();                                                     // 0

public:
    BYTE                m_abyBuffer04[0x400];   // +004 cleared by the constructor, not used otherwise
    BYTE                m_abyBuffer404[0x400];  // +404 cleared by the constructor, not used otherwise
    SVideoLock          m_Lock;                 // +804 the locked frame buffer (CLVIDEO::Lock)
    HWND                m_hWnd;                 // +81C
    int                 m_nWidth;               // +820
    int                 m_nHeight;              // +824
    int                 m_nBitCount;            // +828
    int                 m_nBackBuffers;         // +82C
    int                 m_nFullScreen;          // +830 the Init argument as passed
    bool                m_bInit;                // +834
    bool                m_bFullScreen;          // +835 DirectDraw (CLDDRAW) instead of the DIB (CLDIBVIDEO)
    DWORD               m_dw838;                // +838 0 after Init / Close, not read
    DWORD               m_dw83C;                // +83C -1 after Init / Close, not read
    DWORD               m_adw840[3];            // +840 not used
    SVideoFont          m_aFont[3];             // +84C
    SVideoFontResource  m_aFontResource[5];     // +99C
};

C_ASSERT(sizeof(CLBaseVideo) == (sizeof(void*) == 8 ? 5080 : 0x13A4));
