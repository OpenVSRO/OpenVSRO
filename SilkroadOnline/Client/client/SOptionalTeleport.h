#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SOptionalTeleport: one row of refoptionalteleport.txt (data type 78 of CGlobalDataManager::LoadData
// 0x952890: operator new(0x58), string init 0x8EC840). Filed by id (+0x690) and in the per-region
// vectors (+0x69C). No vptr; names after the id are ours (read order of the columns).
struct SOptionalTeleport
{
    DWORD       dwID;           // +00 column 2
    LWString    strUnused04;    // +04 never written by the loader (column 3 is read and dropped)
    LWString    strName;        // +20 column 4
    WORD        wValue3C;       // +3C column 5
    float       fX;             // +40 column 6
    float       fY;             // +44 column 7
    float       fZ;             // +48 column 8
    DWORD       dwValue4C;      // +4C column 9
    DWORD       dwRegion;       // +50 column 10 (the key of the per-region vectors)
    BYTE        byValue54;      // +54 column 11
};

C_ASSERT(FIELD_OFFSET(SOptionalTeleport, strName) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SOptionalTeleport, wValue3C) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(SOptionalTeleport, dwRegion) == (sizeof(void*) == 8 ? 92 : 0x50));
C_ASSERT(FIELD_OFFSET(SOptionalTeleport, byValue54) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(sizeof(SOptionalTeleport) == (sizeof(void*) == 8 ? 104 : 0x58));
