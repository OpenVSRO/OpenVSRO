#pragma once

#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LString, LWString
#include "SMapQuad.h"

struct IDirect3DTexture9;

// SMapMarker (0xC4; constructor 0x612670, destructor 0x6127A0): a marker of the world map windows
// (CNIFWorldMap +0x9834 / +0x9840 / +0x984C / +0x9858, CIFWorldMap and the fortress map): a named
// place (a fortress structure, an NPC, a destination) drawn as a textured quad. Built by
// CGlobalDataManager::BuildMapDisplayRecords (0x927850) and the world map's marker refresh, freed by
// the map (destructor + free). No RTTI; name ours.
struct SMapMarker
{
    // 0x612670: no textures, no blink; the quad at depth 1.0 / rhw 0.1 (positions and texture
    // coordinates are set by the draw).
    SMapMarker();
    // 0x6127A0: the two strings (inlined by most owners).
    ~SMapMarker();

    DWORD               dwID;               // +0x00 (ctor 0)
    LWString            strName;            // +0x04 the code name ("BARRICADE" markers are not drawn)
    WORD                wRegion;            // +0x20 the region of vPos
    WORD                wPad22;
    D3DXVECTOR3         vPos;               // +0x24 the position in that region
    IDirect3DTexture9*  pTexture;           // +0x30 the texture drawn now (ctor NULL)
    IDirect3DTexture9*  pTexNormal;         // +0x34 strTexture (ctor NULL)
    IDirect3DTexture9*  apTexAlt[2];        // +0x38 "<name>_focus" / "<name>_press" (destinations) or
                                            //       "<name>_d" / "<name>_r" (the blink frames; ctor NULL)
    LString             strTexture;         // +0x40 the picture (".ddj")
    WORD                wWidth;             // +0x5C the size on the map
    WORD                wHeight;            // +0x5E
    SMapQuad            quad;               // +0x60
    BYTE                bBlink;             // +0xC0 pTexture alternates apTexAlt[0] / [1] (timer 12; ctor 0)
    BYTE                abPadC1[3];
};

// Not in the original (fix): releases the cached textures of the world map's destination markers and
// the markers themselves (the original freed the list nodes only).
void ClearMapDestinationMarkers(LList<SMapMarker*>::Type& markers);

C_ASSERT(offsetof(SMapMarker, strName)     == 0x04);
C_ASSERT(offsetof(SMapMarker, wRegion)     == 0x20);
C_ASSERT(offsetof(SMapMarker, vPos)        == 0x24);
C_ASSERT(offsetof(SMapMarker, pTexture)    == 0x30);
C_ASSERT(offsetof(SMapMarker, apTexAlt)    == 0x38);
C_ASSERT(offsetof(SMapMarker, strTexture)  == 0x40);
C_ASSERT(offsetof(SMapMarker, wWidth)      == 0x5C);
C_ASSERT(offsetof(SMapMarker, quad)        == 0x60);
C_ASSERT(offsetof(SMapMarker, bBlink)      == 0xC0);
C_ASSERT(sizeof(SMapMarker) == 0xC4);
