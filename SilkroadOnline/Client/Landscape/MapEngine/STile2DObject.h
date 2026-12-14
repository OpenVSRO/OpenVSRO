#pragma once

// STile2DObject: one object of a tile2d.ifo entry (STile2DInfo::vecObjects; no RTTI, the name is ours).
// 8 bytes: the "{name index, value}" pair of the entry's line and the model SWorld's resource cache
// gives for the name (SWorld::LoadEnvironmentAndObjectInfo 0xA291A0); SWorld::ResetWorldCaches
// (0xA26A30) releases the name again.

#include <windows.h>

class CCompoundObj;

struct STile2DObject
{
    WORD            wNameIndex;     // +0x00 index in SWorld::m_vecModelNames
    WORD            wValue;         // +0x02 the pair's second number
    CCompoundObj*   pModel;         // +0x04 SWorld::m_resourceCache's value of the name
};

C_ASSERT(FIELD_OFFSET(STile2DObject, pModel) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(sizeof(STile2DObject) == (sizeof(void*) == 8 ? 16 : 8));
