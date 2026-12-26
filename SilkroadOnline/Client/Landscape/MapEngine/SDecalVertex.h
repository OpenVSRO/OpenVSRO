#pragma once

// SDecalVertex: one vertex of a decal (SDecalObj2::aVertex; no RTTI, the name is ours). 24 bytes,
// packed like SWorld; the position is the part SWorld::SetCurrentRegion (0xA178B0) moves by the region
// shift, the rest is F6's.

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SDecalVertex
{
    enum { FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 };   // SWorld::RenderTerrainPasses

    D3DXVECTOR3 vPosition;  // +0x00
    D3DCOLOR    dwColor;    // +0x0C
    float       fU;         // +0x10
    float       fV;         // +0x14
};

#pragma pack(pop)

static_assert(sizeof(SDecalVertex) == 24, "the vertex format");
