#pragma once

// WorldMap_MapInfo.h: CWorldMap_MapInfo, one row of worldmap_mapinfo.txt (the world and local map
// pictures). Obj WorldMap_MapInfo.cpp (0x96F600..). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp). No accessor of its own was identified (callers reach m_Data through
// one of the folded "return this + 4" bodies).

#include <windows.h>

#include "client/WorldMapMapData.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CWorldMap_MapInfo (vftable 0xDE0FAC, 1 slot), size 0xB4.
class CWorldMap_MapInfo
{
public:
    // 0x96F610
    CWorldMap_MapInfo();
    // 0x96F600 (scalar deleting dtor 0x96F660)
    virtual ~CWorldMap_MapInfo();                                                  // 0

    // 0x96F680: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SWorldMapMapData m_Data;     // +04
};

C_ASSERT(sizeof(CWorldMap_MapInfo) == (sizeof(void*) == 8 ? 200 : 0xB4));
