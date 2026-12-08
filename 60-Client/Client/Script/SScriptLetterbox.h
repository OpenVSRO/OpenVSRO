#pragma once

#include <windows.h>
#include <stddef.h>
#include <string.h>   // memset

// SScriptLetterbox: the cinema bars of a CGScript (+0x1C4; no RTTI, name ours): two screen quads drawn as
// pre-transformed triangle fans. S_SubTitle starts them sliding in or out (byMode, over dwDurationMs, to
// nBarHeight); Update (0x504550) slides them each frame; Draw (0x51F320) draws them while byMode is set.
// sizeof 0xF4.
struct SScriptLetterbox
{
    // byMode (S_SubTitle "STITLE_START" / "STITLE_FINISH"; Update sets MODE_SHOWN when the bars are in).
    enum { MODE_NONE = 0, MODE_START = 1, MODE_FINISH = 2, MODE_SHOWN = 3 };

    // One pre-transformed vertex of a bar (XYZRHW, diffuse, one texture coordinate; 28 bytes).
    struct SVertex
    {
        float x, y, z, rhw;
        DWORD dwColor;
        float u, v;
    };

    // 0x5071F0 (the constructor) / 0x504520 (index ResetState0xF4): everything 0.
    SScriptLetterbox() { Reset(); }
    void Reset()
    {
        dwDurationMs = 0;
        dwElapsedMs = 0;
        nBarHeight = 0;
        nCurrentHeight = 0;
        byMode = MODE_NONE;
        memset(aTop, 0, sizeof(aTop) + sizeof(aBottom));
    }

    // 0x504550 (CGScript::Update): slide the bars by dwDeltaMs (MODE_START grows them to nBarHeight, then
    // MODE_SHOWN; MODE_FINISH shrinks them, then everything is reset) and lay out both quads at the
    // back buffer's top and bottom edge. 0 while there is nothing to slide (MODE_NONE / MODE_SHOWN).
    int  Update(DWORD dwDeltaMs);
    // 0x51F320 (the tail of CGScript::Render): while byMode is set, both bars untextured in the vertex
    // colour; then the colour argument of stage 0 is the texture again.
    void Draw();

    DWORD   dwDurationMs;     // +0x00 the slide time (S_SubTitle)
    DWORD   dwElapsedMs;      // +0x04 the slide time so far (Update)
    int     nBarHeight;       // +0x08 the bars' height (S_SubTitle)
    int     nCurrentHeight;   // +0x0C the bars' height now (Update)
    BYTE    byMode;           // +0x10 MODE_*: the bars are drawn while set
    BYTE    abyPad11[3];
    SVertex aTop[4];          // +0x14 the upper bar
    SVertex aBottom[4];       // +0x84 the lower bar
};

C_ASSERT(sizeof(SScriptLetterbox::SVertex) == 28);
C_ASSERT(offsetof(SScriptLetterbox, dwElapsedMs)    == 0x04);
C_ASSERT(offsetof(SScriptLetterbox, nBarHeight)     == 0x08);
C_ASSERT(offsetof(SScriptLetterbox, nCurrentHeight) == 0x0C);
C_ASSERT(offsetof(SScriptLetterbox, byMode)         == 0x10);
C_ASSERT(offsetof(SScriptLetterbox, aTop)           == 0x14);
C_ASSERT(offsetof(SScriptLetterbox, aBottom)        == 0x84);
C_ASSERT(sizeof(SScriptLetterbox) == 0xF4);
