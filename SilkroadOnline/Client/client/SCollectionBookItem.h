#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SCollectionBookItem: one row of collectionbook_item.txt (data type 98 of CGlobalDataManager::
// LoadData 0x952890: operator new(0x60), string init 0x8EC9F0), filed by the object id at +0x848.
// No vptr; names after the id are ours (read order of the columns).
struct SCollectionBookItem
{
    DWORD       dwObjectID;     // +00 the id of the object named in column 2
    LWString    str04;          // +04 column 3 (column 4 is read and dropped)
    DWORD       dwValue20;      // +20 column 5
    DWORD       dwValue24;      // +24 column 6
    LWString    str28;          // +28 column 7
    LString     str44;          // +44 column 8 (converted to ANSI)
};

C_ASSERT(FIELD_OFFSET(SCollectionBookItem, dwValue20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SCollectionBookItem, str28) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(SCollectionBookItem, str44) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(sizeof(SCollectionBookItem) == (sizeof(void*) == 8 ? 112 : 0x60));
