#pragma once

// WorldMapInstanceData.h: SWorldMapInstanceData, the data part of one CWorldMap_InstanceInfo
// (WorldMap_InstanceInfo.h). No RTTI, no own functions: name and member names are ours, from
// the data loader 0x952890 (GlobalDataManager.cpp) (data type 71, the CWorldMap_InstanceInfo rows): a row
// gives a name, a second (unused) text, a rectangle of world regions, a 15-bit instance region
// (two byte columns) and a position; one object is made for every region of the rectangle.

#include <windows.h>

#include "BSLib/PoolStl.h"              // LWString
#include "EngineCommon/EngineMath.h"    // Vector3

// SWorldMapInstanceData (0x34). Only the name is initialised by the owner's constructor.
struct SWorldMapInstanceData
{
    DWORD       dwWorldRegion;      // +00 the world region: X | (Z << 8); key of the loader's map
    DWORD       dwInstanceRegion;   // +04 the instance region (bit 15 clear)
    Vector3     vPos;               // +08 the position column triple (integers in the file)
    LWString    strName;            // +14 the first text column
    WORD        wInstanceRegion;    // +30 bits 0..14 the instance region again; bit 15 is kept
};

C_ASSERT(sizeof(SWorldMapInstanceData) == (sizeof(void*) == 8 ? 64 : 0x34));
