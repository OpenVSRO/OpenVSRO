#pragma once

// WorldMapDungeonData.h: SWorldMapDungeonData, the data part of CWorldMap_DungeonMapInfo
// (WorldMap_DungeonMapInfo.h). No RTTI; name and member names ours (the 2011 media has no
// dungeon map file; the meanings follow the world map record: names, a picture, area columns).
// Destructor 0x62C070 (out of line); constructor inline.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString, LString

// SWorldMapDungeonData (0x88)
struct SWorldMapDungeonData
{
    int         nID;                // +00
    LWString    strNameCode;        // +04
    LWString    strName;            // +20
    BYTE        byType;             // +3C
    BYTE        byFloor;            // +3D
    int         anArea[9];          // +40 integer columns 6..14
    float       fScale;             // +64
    LString     strTexture;         // +68
    int         nLinkID;            // +84 the last integer column
};

C_ASSERT(FIELD_OFFSET(SWorldMapDungeonData, anArea) == (sizeof(void*) == 8 ? 76 : 0x40));
C_ASSERT(sizeof(SWorldMapDungeonData) == (sizeof(void*) == 8 ? 160 : 0x88));
