#pragma once

// SBlockMapData: one terrain block as the region height file "<z>\<x>.m" stores it (no RTTI, the name
// is ours). 2575 bytes, packed: SWorld::CreateBlockCache (0xA35C50) reads it raw into the head of the
// SBlockCache, from file offset 12 + 2575 * (cell z * 6 + cell x).

#include <windows.h>

#include "SMapVertex.h"

#pragma pack(push, 1)

struct SBlockMapData
{
    enum
    {
        kVerticesPerSide    = 17,
        kTilesPerSide       = 16,
        WATER_NONE          = 0xFF,     // byWaterType when the region's object group is enabled
        FLAG_NO_TERRAIN     = 0x01,     // byFlags: the terrain passes skip the block (SWorld::RenderTerrainPasses)
    };

    BYTE        byFlags;                                        // +0x000 FLAG_*
    BYTE        abHeader[3];                                    // +0x001
    WORD        wEnvironmentId;                                 // +0x004 the environment.ifo record (SWorld::UpdateEnvironment)
    SMapVertex  aVertex[kVerticesPerSide * kVerticesPerSide];   // +0x006
    BYTE        byWaterType;                                    // +0x7ED 0: reflecting water (alpha by depth), 1: plain water, WATER_NONE
    BYTE        byWaterFlag;                                    // +0x7EE 0 / 0xFF: no water; SBlockCache::BuildAlphaTexture: 0 dry, 1 all under
                                                                //        water, 2 shallow (some dry), 3 deep and dry
    float       fWaterHeight;                                   // +0x7EF
    WORD        awTile[kTilesPerSide * kTilesPerSide];          // +0x7F3
    float       fHeightMax;                                     // +0x9F3
    float       fHeightMin;                                     // +0x9F7
    BYTE        abReserved[20];                                 // +0x9FB
};

#pragma pack(pop)
