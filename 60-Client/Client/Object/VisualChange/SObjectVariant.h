#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LString

// SObjectVariant: one row of data type 65 of CGlobalDataManager::LoadData (ParseObjectVariant
// 0x94CCB0), filed by the ID of the row's object in the map at +0x614. Held by value; no vptr, name
// ours (after the index name of the reader).
struct SObjectVariant
{
    LString     strValue1;          // +00 column 3 (ANSI)
    BYTE        byPriority;         // +1C column 5 (asserted <= 255)
    BYTE        _pad1D[3];
    LString     strValue2;          // +20 column 4 (ANSI)
};

C_ASSERT(offsetof(SObjectVariant, byPriority) == 0x1C);
C_ASSERT(offsetof(SObjectVariant, strValue2)  == 0x20);
C_ASSERT(sizeof(SObjectVariant) == 0x3C);
