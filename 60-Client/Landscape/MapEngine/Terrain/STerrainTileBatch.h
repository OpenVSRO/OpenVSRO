#pragma once

// STerrainTileBatch: one tile texture of a terrain layer (SLOD::aTile; no RTTI, the name is ours). 6
// bytes, packed like SWorld: the tile word of the vertices that use it and the triangles of the layer's
// index buffer it draws. SBlockCache::BuildTerrainLayer (0xA27880) fills it, SWorld::RenderTerrainPasses
// (0xA1FDB0) draws one batch per tile, SBlockCache::ReleaseTerrainLayer (0xA232A0) drops the tile's
// texture reference.

#include <windows.h>

#pragma pack(push, 1)

struct STerrainTileBatch
{
    enum
    {
        TILE_MASK           = 0x3FF,    // wTexture: the tile2d.ifo entry (SWorld::m_apTerrainTexture)
        TEXTURE_SCALE_SHIFT = 13,       // wTexture >> 13: the texture scale (SWorld::m_amatTextureScale)
    };

    WORD    wTexture;       // +0x00 SMapVertex::wTexture of the tile's vertices
    WORD    wStartIndex;    // +0x02 the first index of the batch in SLOD::pIndexBuffer
    WORD    wTriangleCount; // +0x04
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(STerrainTileBatch, wStartIndex)    == 2);
C_ASSERT(FIELD_OFFSET(STerrainTileBatch, wTriangleCount) == 4);
C_ASSERT(sizeof(STerrainTileBatch) == 6);
