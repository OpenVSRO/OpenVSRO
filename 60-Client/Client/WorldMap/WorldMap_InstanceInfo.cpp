#include "WorldMap_InstanceInfo.h"

// 0x62C400
CWorldMap_InstanceInfo::CWorldMap_InstanceInfo()
{
}

// 0x62C3C0
CWorldMap_InstanceInfo::~CWorldMap_InstanceInfo()
{
}

// 0x62C360
SWorldMapInstanceData* CWorldMap_InstanceInfo::GetData()
{
    return &m_Data;
}
