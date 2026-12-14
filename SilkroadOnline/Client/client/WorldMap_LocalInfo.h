#pragma once

// WorldMap_LocalInfo.h: CWorldMap_LocalInfo, one row of worldmap_localinfo.txt (the shop / place marks
// of the local maps). Obj 0x96F0C0..0x96F600 (file name from the class). Created and read by the
// data loader 0x952890 (GlobalDataManager.cpp); used by the world map window CNIFWorldMap.

#include <windows.h>

#include "client/WorldMapLocalData.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CWorldMap_LocalInfo (vftable 0xDE0FA4, 1 slot), size 0xE0.
class CWorldMap_LocalInfo
{
public:
    // 0x96F240
    CWorldMap_LocalInfo();
    // 0x96F230 (scalar deleting dtor 0x96F260)
    virtual ~CWorldMap_LocalInfo();                                                  // 0

    // 0x96F4E0
    SWorldMapLocalData* GetData();
    // 0x96F280: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SWorldMapLocalData m_Data;     // +04
};

C_ASSERT(sizeof(CWorldMap_LocalInfo) == (sizeof(void*) == 8 ? 256 : 0xE0));
