#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"              // LWString
#include "EngineCommon/EngineMath.h"    // Vector3

// SForceAddObject: one row of force_addobject.txt (data type 61 of CGlobalDataManager::LoadData
// 0x952890: operator new(0x3C), string init 0x8EC740), appended to CGlobalDataManager's list at
// +0x5FC. CreateRegisteredWorldObjects (0x927620) hands every row to the world (SWorld::RegisterWorldObject, slot 45).
// No vptr; names ours from that call.
struct SForceAddObject
{
    LWString    strCodeName;    // +00 column 2
    BYTE        byRegionX;      // +1C column 3 (region id low byte)
    BYTE        byRegionZ;      // +1D column 4 (region id high byte)
    Vector3     vPos;           // +20 columns 5..7
    float       fAngle;         // +2C column 8
    BYTE        byValue30;      // +30 column 9
    BYTE        byValue31;      // +31 column 10
    DWORD       dwFortressID;   // +34 the id of the fortress named in column 11 (FindMapCategoryIdByName)
    DWORD       dwKey;          // +38 dwFortressID | byValue30 << 24 | byValue31 << 16
};

C_ASSERT(FIELD_OFFSET(SForceAddObject, byRegionX) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(SForceAddObject, vPos) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(FIELD_OFFSET(SForceAddObject, fAngle) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(FIELD_OFFSET(SForceAddObject, byValue30) == (sizeof(void*) == 8 ? 52 : 0x30));
C_ASSERT(FIELD_OFFSET(SForceAddObject, dwFortressID) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(sizeof(SForceAddObject) == (sizeof(void*) == 8 ? 64 : 0x3C));
