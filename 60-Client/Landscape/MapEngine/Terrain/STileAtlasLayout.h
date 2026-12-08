#pragma once

// STileAtlasLayout: one layout of a terrain layer's alpha atlas (SWorld::s_aTileAtlasLayout, 0x00EC5190;
// no RTTI, the name is ours). 44 bytes: room for nCapacity tiles in nColumns x nRows cells, and per
// terrain layer the atlas texture's size (filled at run time by SWorld::OnDeviceCreated 0x9EFC60, F6,
// with the per-tile texture-coordinate buffers SWorld::m_apTileTexCoordBuffer). Each tile's cell is
// (16 >> layer) + 1 texels square. SBlockCache::BuildTerrainLayer (0xA27880) picks the layout by the
// layer's tile count (SWorld::s_anTileAtlasLayoutByCount).

#include <windows.h>

#pragma pack(push, 1)

struct STileAtlasLayout
{
    enum { kLayerCount = 4 };

    struct SLayerSize
    {
        int nWidth;     // +0x00 texels
        int nHeight;    // +0x04
    };

    int         nCapacity;              // +0x00 tiles
    int         nColumns;               // +0x04
    int         nRows;                  // +0x08
    SLayerSize  aLayer[kLayerCount];    // +0x0C by terrain layer (OnDeviceCreated)
};

#pragma pack(pop)

C_ASSERT(sizeof(STileAtlasLayout::SLayerSize) == 8);
C_ASSERT(FIELD_OFFSET(STileAtlasLayout, nColumns) == 0x04);
C_ASSERT(FIELD_OFFSET(STileAtlasLayout, nRows)    == 0x08);
C_ASSERT(FIELD_OFFSET(STileAtlasLayout, aLayer)   == 0x0C);
C_ASSERT(sizeof(STileAtlasLayout) == 44);
