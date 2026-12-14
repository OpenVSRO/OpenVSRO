#pragma once

// WorldMapLocalData.h: SWorldMapLocalData, the data part of CWorldMap_LocalInfo
// (WorldMap_LocalInfo.h). No RTTI; name and member names ours (worldmap_localinfo.txt has no
// column names: "11001 1 SN_ZONE_11001 <town> <shop> <map name> 0 1 -1 -1 413 459 0 0 255 255 255
// 0 0 1"). Out-of-line constructor 0x96F0C0 and destructor 0x96F120.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString, LString

// SWorldMapLocalData (0xDC)
struct SWorldMapLocalData
{
    int         nID;                // +00
    BYTE        byType;             // +04
    LWString    strNameCode;        // +08 SN_ZONE_11001
    LWString    strTownName;        // +24 (designer text)
    LWString    strPlaceName;       // +40 (designer text)
    LWString    strMapName;         // +5C (designer text)
    int         anPlacement[8];     // +78 integer columns 7..14; 11 / 12 hold the position on the map picture
    DWORD       dwColor;            // +98 0xFF000000 | R << 16 | G << 8 | B (columns 15..17)
    BYTE        abyFlag[3];         // +9C columns 18..20
    float       fScale;             // +A0 1.0 (set by Read, no column)
    LString     strUnused;          // +A4 never written by Read
    LWString    strLast;            // +C0 the column after the flags (absent in the 2011 file)
};

C_ASSERT(FIELD_OFFSET(SWorldMapLocalData, dwColor) == (sizeof(void*) == 8 ? 168 : 0x98));
C_ASSERT(FIELD_OFFSET(SWorldMapLocalData, strLast) == (sizeof(void*) == 8 ? 216 : 0xC0));
C_ASSERT(sizeof(SWorldMapLocalData) == (sizeof(void*) == 8 ? 248 : 0xDC));
