#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LWString
#include "CGFontTexture.h"
#include "SMapQuad.h"

struct IDirect3DTexture9;

// SMapOverlay (0x160; constructor 0x6125E0, destructor 0x612800): an overlay of the world map
// windows: a text label (a town or area name of worldmap_localinfo.txt) or an icon quad (a local
// info icon, a quest / monster area target of the guide). CNIFWorldMap keeps the map's own overlays
// at +0x9828 and the custom ones at +0x229CC. No RTTI; name ours.
struct SMapOverlay
{
    enum
    {
        TYPE_TEXT = 1,   // the font text at ptScreen
        TYPE_ICON = 2,   // pTexture on quad
    };

    // 0x6125E0: the strings and the font; nothing else is initialised.
    SMapOverlay();
    // 0x612800: the strings and the font (inlined by most owners).
    ~SMapOverlay();

    int                 nType;          // +0x00 TYPE_*
    DWORD               dw04;           // +0x04
    int                 nDirection;     // +0x08 the local info's first placement column (text: 1 "<-" before, 2 "->" after)
    DWORD               dwMapId;        // +0x0C the map the overlay belongs to (0: the world overview)
    int                 nFontId;        // +0x10 the local info's font column
    DWORD               dw14;           // +0x14
    LWString            strName;        // +0x18 the text key (TYPE_TEXT) or the picture (TYPE_ICON)
    CGFontTexture       font;           // +0x34 the laid-out text (TYPE_TEXT)
    IDirect3DTexture9*  pTexture;       // +0x9C the picture (TYPE_ICON)
    int                 nWidth;         // +0xA0
    int                 nHeight;        // +0xA4
    float               fTexScale;      // +0xA8 the texture coordinates run 0 .. fTexScale
    POINT               ptScreen;       // +0xAC the position on the screen
    POINT               ptMap;          // +0xB4 the position on the map picture
    int                 nRegionX;       // +0xBC the region the overlay is placed in
    int                 nRegionZ;       // +0xC0
    SMapQuad            quad;           // +0xC4 (TYPE_ICON)
    BYTE                b124;           // +0x124 (ctor 0)
    BYTE                abPad125[3];
    LString             str128;         // +0x128
    LWString            strTooltip;     // +0x144 the local info's last column
};

C_ASSERT(offsetof(SMapOverlay, strName)     == 0x18);
C_ASSERT(offsetof(SMapOverlay, font) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(offsetof(SMapOverlay, pTexture) == (sizeof(void*) == 8 ? 176 : 0x9C));
C_ASSERT(offsetof(SMapOverlay, fTexScale) == (sizeof(void*) == 8 ? 192 : 0xA8));
C_ASSERT(offsetof(SMapOverlay, ptScreen) == (sizeof(void*) == 8 ? 196 : 0xAC));
C_ASSERT(offsetof(SMapOverlay, ptMap) == (sizeof(void*) == 8 ? 204 : 0xB4));
C_ASSERT(offsetof(SMapOverlay, nRegionX) == (sizeof(void*) == 8 ? 212 : 0xBC));
C_ASSERT(offsetof(SMapOverlay, quad) == (sizeof(void*) == 8 ? 220 : 0xC4));
C_ASSERT(offsetof(SMapOverlay, b124) == (sizeof(void*) == 8 ? 316 : 0x124));
C_ASSERT(offsetof(SMapOverlay, str128) == (sizeof(void*) == 8 ? 320 : 0x128));
C_ASSERT(offsetof(SMapOverlay, strTooltip) == (sizeof(void*) == 8 ? 352 : 0x144));
C_ASSERT(sizeof(SMapOverlay) == (sizeof(void*) == 8 ? 384 : 0x160));
