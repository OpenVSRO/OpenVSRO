#pragma once

// STile2DInfo: one entry of tile2d.ifo (SWorld::m_vecTile2DInfo "m_s2DTileInfo"; no RTTI, the name is
// ours). 0x4C bytes, plain heap (operator new(0x4C) in SWorld::LoadEnvironmentAndObjectInfo 0xA291A0;
// the constructor 0xA14010 and the destructor 0xA05180 are the members' own; SWorld::ResetWorldCaches
// 0xA26A30 deletes it).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LString / LVector
#include "STile2DObject.h"

struct STile2DInfo
{
    LString                         strName;        // +0x00 the lowercased name
    LString                         strTexture;     // +0x1C the texture name (empty: none; SWorld::m_mapTile2DTextures)
    DWORD                           dwId;           // +0x38 the line's id (hex)
    LVector<STile2DObject>::Type    vecObjects;     // +0x3C the "{name index, value}" pairs with a model
};

C_ASSERT(FIELD_OFFSET(STile2DInfo, strTexture) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(STile2DInfo, dwId) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(FIELD_OFFSET(STile2DInfo, vecObjects) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(sizeof(STile2DInfo) == (sizeof(void*) == 8 ? 96 : 0x4C));
