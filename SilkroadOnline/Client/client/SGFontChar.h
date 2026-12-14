#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "CNGFontCharManager.h"     // STexDescEG (the glyph's atlas slot, shared with SNGFontChar)

// SGFontChar (the element of CMemPool<"GFONT1", SGFontChar, 100, 1>): one rasterised glyph of the older
// font path (GFontChar.cpp), handed out (reference counted) by g_GFontCharManager (0x00EEDD28, see
// CGFontCharManager.h) and laid out by CGFontTexture. Its layout is the one of SNGFontChar (same
// atlas-slot sub-object at +0x0C, same uv rect, same origin). The +0x08 word is the glyph's cache key:
// the character in the low word, the face style in byte 2 and the font index in byte 3.
struct SGFontChar
{
    short          nWidth;     // +0x00 advance width in pixels
    WORD           wPad02;     // +0x02
    DWORD          dwState;    // +0x04 RenderGlyphToTexture sets 1
    union
    {
        DWORD      dwKey;      // +0x08 the cache key (CGFontCharManager::AcquireGlyph)
        struct
        {
            WORD   wChar;      // +0x08 the character (10 breaks a line); GetCharacterCode 0x8B2B20
            BYTE   byStyle;    // +0x0A the face style of the key
            BYTE   byFont;     // +0x0B the font index of the key
        };
    };
    STexDescEG tex;        // +0x0C atlas slot (GetSlotHeight 0xBBDCB0 = the glyph height)
    float          uMin;       // +0x28 uv rect in the atlas page
    float          vMin;       // +0x2C
    float          uMax;       // +0x30
    float          vMax;       // +0x34
    short          nOriginX;   // +0x38 gmptGlyphOrigin.x: added before the glyph
    WORD           wPad3A;     // +0x3A

    // 0x8B0720 (the pool's New): the atlas-slot sub-object's constructor.
    SGFontChar();
    // 0x8B0890 (the pool's Delete): the atlas-slot sub-object's destructor.
    ~SGFontChar();

    // 0x8B2290: draw the glyph at (x, y) in dwColor (first its shadow one pixel lower right in the alpha
    // of dwColor when bShadow), scaled by fScale; nothing when it lies off the back buffer.
    void Draw(float x, float y, DWORD dwColor, int bShadow, float fScale);
    // 0x8B1F80: draw the glyph cell at (x, y), nWidth pixels wide, as an inverted (highlighted) quad.
    void DrawHighlighted(float x, float y, int nWidth);
};
C_ASSERT(sizeof(SGFontChar) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(SGFontChar, dwKey)    == 0x08);
C_ASSERT(offsetof(SGFontChar, wChar)    == 0x08);
C_ASSERT(offsetof(SGFontChar, byFont)   == 0x0B);
C_ASSERT(offsetof(SGFontChar, tex) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SGFontChar, uMin) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SGFontChar, nOriginX) == (sizeof(void*) == 8 ? 64 : 0x38));
