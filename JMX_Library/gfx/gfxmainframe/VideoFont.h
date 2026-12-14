#pragma once

// VideoFont.h: SVideoFont, one of the three GDI font slots of CLBaseVideo (+0x84C, 0x70 bytes each).
// No name in the binary (names ours). Filled by the font setter 0xBAD260 (CreateFontA with the
// height, weight and face name; called only from the dead 0xBAB550), deleted by the CLBaseVideo
// destructor.

#include <windows.h>

struct SVideoFont
{
    HFONT   hFont;              // +00
    BYTE    bCreated;           // +04 hFont is valid
    BYTE    byPad05;            // +05
    WORD    wWeight;            // +06
    WORD    wHeight;            // +08
    char    szFaceName[100];    // +0A
    BYTE    abyPad6E[2];        // +6E
};

C_ASSERT(sizeof(SVideoFont) == (sizeof(void*) == 8 ? 120 : 0x70));
