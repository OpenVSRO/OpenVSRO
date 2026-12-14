#pragma once

// SLOD: one terrain layer of a block (SBlockCache::apLayer; layer n draws every (1 << n)-th vertex). No
// RTTI of its own; the name is the CMemPool's template argument (CMemPool<"MAP004", SLOD, 500, 1> at
// SWorld+0x2573). sizeof 304: the pool's object size. Packed like SWorld (Map.cpp builds under
// #pragma pack(1)); the destructor is trivial (the pool only checks and poisons the object).
//
// Built by SBlockCache::BuildTerrainLayer (0xA27880): the distinct tiles of the layer's vertices (at most
// kMaxTiles), each with its cell of the alpha atlas (the tile's coverage, A1R5G5B5) and its batch of
// triangles in the layer's index buffer. Drawn by SWorld::RenderTerrainPasses (0xA1FDB0), released by
// SBlockCache::ReleaseTerrainLayer (0xA232A0) and SBlockCache::ResetForPool (0xA033D0).

#include <windows.h>
#include <d3d9.h>

#include "STerrainTileBatch.h"

class IIBStaticW;

#pragma pack(push, 1)

struct SLOD
{
    enum { kMaxTiles = 49 };

    BYTE                byAtlasLayout;      // +0x000 SWorld::s_aTileAtlasLayout index (by the tile count)
    BYTE                nTiles;             // +0x001 entries of aTile
    IDirect3DTexture9*  pAlphaAtlas;        // +0x002 the tiles' coverage, one cell per tile (D3DPOOL_MANAGED)
    STerrainTileBatch   aTile[kMaxTiles];   // +0x006 in the order of the tiles' sort keys
    IIBStaticW*         pIndexBuffer;       // +0x12C every batch's triangles (resource manager)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SLOD, nTiles)       == 0x001);
C_ASSERT(FIELD_OFFSET(SLOD, pAlphaAtlas)  == 0x002);
C_ASSERT(FIELD_OFFSET(SLOD, aTile) == (sizeof(void*) == 8 ? 10 : 0x006));
C_ASSERT(FIELD_OFFSET(SLOD, pIndexBuffer) == (sizeof(void*) == 8 ? 304 : 0x12C));
C_ASSERT(sizeof(SLOD) == (sizeof(void*) == 8 ? 312 : 304));
