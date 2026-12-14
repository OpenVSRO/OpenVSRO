#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SCollectionBookTheme: one row of collectionbook_theme.txt (data type 97 of CGlobalDataManager::
// LoadData 0x952890: operator new(0x5C), string init 0x8EC9C0), filed by id at +0x83C. No vptr;
// names after the id are ours (read order of the columns).
struct SCollectionBookTheme
{
    DWORD       dwID;           // +00 column 2 (column 3 is read and dropped)
    LWString    str04;          // +04 column 4
    LWString    str20;          // +20 column 5
    LWString    str3C;          // +3C column 6
    DWORD       dwValue58;      // +58 column 7
};

C_ASSERT(FIELD_OFFSET(SCollectionBookTheme, str3C) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(SCollectionBookTheme, dwValue58) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(sizeof(SCollectionBookTheme) == (sizeof(void*) == 8 ? 112 : 0x5C));
