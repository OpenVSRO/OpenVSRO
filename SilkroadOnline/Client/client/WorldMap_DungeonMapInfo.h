#pragma once

// WorldMap_DungeonMapInfo.h: CWorldMap_DungeonMapInfo, one dungeon map of the world map window. Obj
// 0x62C100..0x62C3C0 (file name from the class). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp); read by CNIFWorldMap / CIFWorldMap through GetData.

#include <windows.h>

#include "client/WorldMapDungeonData.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CWorldMap_DungeonMapInfo (vftable 0xD9A2C8, 1 slot), size 0x8C.
class CWorldMap_DungeonMapInfo
{
public:
    // 0x62C110
    CWorldMap_DungeonMapInfo();
    // 0x62C100 (scalar deleting dtor 0x62C150)
    virtual ~CWorldMap_DungeonMapInfo();                                                  // 0

    // 0x62C360 (the folded "return this + 4" body, see CWorldMap_InstanceInfo::GetData)
    SWorldMapDungeonData* GetData();
    // 0x62C170: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SWorldMapDungeonData m_Data;     // +04
};

C_ASSERT(sizeof(CWorldMap_DungeonMapInfo) == (sizeof(void*) == 8 ? 168 : 0x8C));
