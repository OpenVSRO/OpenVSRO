#pragma once

// STileTexCoordVertex: one vertex of a terrain tile's texture-coordinate buffer
// (SWorld::m_apTileTexCoordBuffer[layer][atlas layout][tile]; no RTTI, the name is ours). D3DFVF_TEX2,
// 16 bytes: stream 1 of the terrain lighting pass (SWorld::m_pTerrainLightingDeclaration: TEXCOORD0 /
// TEXCOORD1). SWorld::OnDeviceCreated (0x9EFC60) fills the 289 vertices in the order of
// SWorld::s_awGridVertexRemap.

#include <windows.h>
#include <d3d9.h>

struct STileTexCoordVertex
{
    enum { FVF = D3DFVF_TEX2 };

    float fAtlasU;      // +0x00 in the tile's cell of the layer's alpha atlas (half a texel inside)
    float fAtlasV;      // +0x04
    float fTileU;       // +0x08 the tile texture: grid column * 0.25 (scaled by SWorld::m_amatTextureScale)
    float fTileV;       // +0x0C grid row * 0.25
};

static_assert(sizeof(STileTexCoordVertex) == 16, "the vertex format");
