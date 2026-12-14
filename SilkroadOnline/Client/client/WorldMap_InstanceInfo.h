#pragma once

// WorldMap_InstanceInfo.h: CWorldMap_InstanceInfo, the world map's link from a world region to
// an instance (dungeon) region (obj 0x62C3C0..0x62C460; file name from the class, no path
// string). Created and filled by the data loader 0x952890 (GlobalDataManager.cpp) (data type 71) through
// GetData; read by the world map window CNIFWorldMap.

#include <windows.h>

#include "client/WorldMapInstanceData.h"

// CWorldMap_InstanceInfo (vftable 0xD9A2D0, 1 slot), size 0x38.
class CWorldMap_InstanceInfo
{
public:
    // 0x62C400
    CWorldMap_InstanceInfo();
    // 0x62C3C0 (scalar deleting dtor 0x62C420)
    virtual ~CWorldMap_InstanceInfo();                                          // 0

    // 0x62C360 (one body for every "return this + 4" accessor of the client: ICF fold).
    SWorldMapInstanceData* GetData();

public:
    SWorldMapInstanceData   m_Data;     // +04
};

C_ASSERT(sizeof(CWorldMap_InstanceInfo) == (sizeof(void*) == 8 ? 72 : 0x38));
