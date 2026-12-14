#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SGhachaTreeItem: an item leaf of refgachatreeforclientuidata.txt (data type 67 of
// CGlobalDataManager::LoadData, ReadCategoryHierarchy 0x745100: operator new(0x28)), filed in its
// SGhachaTreeCategory. No vptr, name ours.
struct SGhachaTreeItem
{
    WORD        wTypeID;            // +00 the packed TypeID of the row (columns 2..5)
    WORD        wPad02;             // +02 not written
    DWORD       dwItemID;           // +04 column 8 (the category's key)
    LWString    strName;            // +08 column 9
    BYTE        byValue24;          // +24 column 10
    BYTE        _pad25[3];
};

C_ASSERT(offsetof(SGhachaTreeItem, strName)   == 0x08);
C_ASSERT(offsetof(SGhachaTreeItem, byValue24) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(SGhachaTreeItem) == (sizeof(void*) == 8 ? 48 : 0x28));
