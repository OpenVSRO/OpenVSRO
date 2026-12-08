#pragma once

// SBlockDetailEntry: one detail object of a terrain block (SBlockCache::vecDetail; no RTTI, the name is
// ours). 93 bytes, packed like SWorld. SBlockCache::BuildTerrainLayer (0xA27880, layer 0) scatters them:
// per 20x20 tile cell, each model of the tile's tile2d.ifo entry by its probability, at a random point on
// the terrain, turned by a random angle about y, lit by the region's light map. The region shift of
// SWorld::SetCurrentRegion moves the position (0xA14070); SWorld::UpdateWorld (0xA2CF60) fades the
// entries of the nine nearest blocks by their distance from the eye; the draw is F5's.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3 / D3DXMATRIX
#include "Landscape/MapEngine/MapObject/SMapObjectFade.h"

class CCompoundObj;

#pragma pack(push, 1)

struct SBlockDetailEntry
{
    // The rows of the world matrix are the members up to fW: rotation rows, then the position.
    const D3DXMATRIX* GetWorldMatrix() const { return reinterpret_cast<const D3DXMATRIX*>(&vAxisX); }

    D3DXVECTOR3     vAxisX;         // +0x00 world matrix row 1 (cos, 0, sin)
    float           fAxisXW;        // +0x0C 0
    D3DXVECTOR3     vAxisY;         // +0x10 row 2 (0, 1, 0)
    float           fAxisYW;        // +0x1C 0
    D3DXVECTOR3     vAxisZ;         // +0x20 row 3 (-sin, 0, cos)
    float           fAxisZW;        // +0x2C 0
    D3DXVECTOR3     vPosition;      // +0x30 row 4: the place, relative to the current region
    float           fW;             // +0x3C 1
    DWORD           dwAlpha;        // +0x40 0xFFFFFFFF; fade.fAlpha as a byte (SWorld::UpdateWorld, while the fade runs)
    SMapObjectFade  fade;           // +0x44 within 480 of the eye (SWorld::UpdateWorld)
    BYTE            ab51[4];        // +0x51
    float           fBrightness;    // +0x55 the region's light map at the tile / 382.5
    CCompoundObj*   pModel;         // +0x59 STile2DObject::pModel
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, vAxisY)      == 0x10);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, vAxisZ)      == 0x20);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, vPosition)   == 0x30);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, fW)          == 0x3C);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, dwAlpha)     == 0x40);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, fade)        == 0x44);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, ab51)        == 0x51);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, fBrightness) == 0x55);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, pModel)      == 0x59);
C_ASSERT(sizeof(SBlockDetailEntry) == 93);
