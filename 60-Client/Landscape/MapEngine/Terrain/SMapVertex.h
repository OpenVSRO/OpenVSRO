#pragma once

// SMapVertex: one vertex of a terrain block's 17x17 grid as the region height file "<z>\<x>.m" stores
// it (SBlockMapData::aVertex; no RTTI, the name is ours). 7 bytes, packed.

#include <windows.h>

#pragma pack(push, 1)

struct SMapVertex
{
    float   fHeight;        // +0x00
    WORD    wTexture;       // +0x04 the tile: bits 0..9 the tile2d.ifo entry, bits 13..15 its texture scale
                            //       (SWorld::m_amatTextureScale; SBlockCache::BuildTerrainLayer)
    BYTE    byNormal;       // +0x06 the vertex normal: index in the normal table g_avTerrainNormal
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SMapVertex, wTexture)     == 4);
C_ASSERT(FIELD_OFFSET(SMapVertex, byNormal)     == 6);
C_ASSERT(sizeof(SMapVertex) == 7);
