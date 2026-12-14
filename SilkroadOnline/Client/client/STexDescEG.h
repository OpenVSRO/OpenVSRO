#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3DTexture9

struct STexData;

// STexDescEG (objengine\ObjEngine.cpp; the name is the one of the asserts "pTexDescEG->bReleased" /
// "bReleased"): a rectangle handed out by the texture page manager g_TextureMgr (CTextureMgr): a
// horizontal strip nHeight rows high at nOffsetY of a page texture nTexWidth x nTexHeight. The font glyph
// records embed one (SNGFontChar / SGFontChar +0x0C) for their atlas slot. No RTTI, no vtable.
struct STexDescEG
{
    int       nTexWidth;    // +0x00 the page width: the width rounded up to a power of two (at least 16)
    int       nTexHeight;   // +0x04 the page height (512)
    int       nOffsetY;     // +0x08 the first row of the strip in the page
    int       nWidth;       // +0x0C the asked width
    int       nHeight;      // +0x10 the asked height (the strip height)
    BYTE      bReleased;    // +0x14 1 while no strip is held
    BYTE      abPad15[3];   // +0x15
    STexData* pPage;        // +0x18 the page holding the strip (NULL while released)

    // 0xBBDC20: no page, released.
    STexDescEG();
    // 0xBBDC30: asserts (ObjEngine.cpp line 269) that the strip was given back.
    ~STexDescEG();

    // 0xBBDC10: the page texture (NULL without a page).
    IDirect3DTexture9* GetTexture() const;
    // 0xBBDC60: the strip's left edge in the page (always 0).
    int GetSlotX() const { return 0; }
    // 0xBBDC70
    int GetSlotY() const { return nOffsetY; }
    // 0xBBDC80
    int GetTexWidth() const { return nTexWidth; }
    // 0xBBDC90
    int GetTexHeight() const { return nTexHeight; }
    // 0xBBDCA0
    int GetSlotWidth() const { return nWidth; }
    // 0xBBDCB0
    int GetSlotHeight() const { return nHeight; }
};
C_ASSERT(sizeof(STexDescEG) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(STexDescEG, nOffsetY)   == 0x08);
C_ASSERT(offsetof(STexDescEG, nHeight)    == 0x10);
C_ASSERT(offsetof(STexDescEG, bReleased)  == 0x14);
C_ASSERT(offsetof(STexDescEG, pPage)      == 0x18);
