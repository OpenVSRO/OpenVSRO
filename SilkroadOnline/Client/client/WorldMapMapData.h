#pragma once

// WorldMapMapData.h: SWorldMapMapData, the data part of CWorldMap_MapInfo (WorldMap_MapInfo.h).
// No RTTI; name ours, member names from the header line of worldmap_mapinfo.txt. Implicit
// constructor 0x96F4F0 (no caller), destructor 0x96F540.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString, LString

// SWorldMapMapData (0xB0)
struct SWorldMapMapData
{
    int         nID;                // +00 Map ID
    BYTE        byType;             // +04 0: world map, 1: local map
    LWString    strName;            // +08 Name (Skip)
    LString     strTexture;         // +24 Addr (the .ddj file)
    int         nTextureWidth;      // +40 Texture Size_x
    int         nTextureHeight;     // +44 Texture Size_y
    int         nPicWidth;          // +48 Pic Area_x
    int         nPicHeight;         // +4C Pic Area_y
    int         nDrawX;             // +50 Draw x
    int         nDrawY;             // +54 Draw y
    int         nRegionLeft;        // +58
    int         nRegionTop;         // +5C
    int         nRegionRight;       // +60
    int         nRegionBottom;      // +64
    int         nLeftTopX;          // +68 coordinates LT_x
    int         nLeftTopY;          // +6C LT_y
    int         nRightBottomX;      // +70 RB_x
    int         nRightBottomY;      // +74 RB_y
    LWString    strOption1;         // +78 two columns without a header name ("xxx" in the file)
    LWString    strOption2;         // +94
};

C_ASSERT(FIELD_OFFSET(SWorldMapMapData, nTextureWidth) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(sizeof(SWorldMapMapData) == (sizeof(void*) == 8 ? 192 : 0xB0));
