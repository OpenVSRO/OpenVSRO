#pragma once

#include <windows.h>
#include <stddef.h>                     // offsetof

#include "BSLib/PoolStl.h"              // LWString / LMap
#include "client/SGhachaTreeItem.h"

// SGhachaTreeCategory: a category node of refgachatreeforclientuidata.txt (data type 67 of
// CGlobalDataManager::LoadData, ReadCategoryHierarchy 0x745100: operator new(0x30)). The tree is a
// map of categories (CGlobalDataManager::m_pGhachaTree, +0x520). No vptr, name ours. Destructor
// 0x744F90 (index DestroyEntry): the item map, then the name; the items themselves are freed by
// CGlobalDataManager::ReleaseAllData (DestroyGhachaTree 0x7453A0) first.
struct SGhachaTreeCategory
{
    // 0x745060: wTypeID 0, the name and the item map empty (dwCategoryID is left as it is).
    SGhachaTreeCategory()
        : wTypeID(0)
    {
    }

    WORD                                    wTypeID;        // +00 the packed TypeID of the row (columns 2..5)
    WORD                                    wPad02;         // +02 not written
    DWORD                                   dwCategoryID;   // +04 column 6 (the tree key)
    LWString                                strName;        // +08 column 7
    LMap<DWORD, SGhachaTreeItem*>::Type     mapItems;       // +24
};

C_ASSERT(offsetof(SGhachaTreeCategory, strName)  == 0x08);
C_ASSERT(offsetof(SGhachaTreeCategory, mapItems) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(SGhachaTreeCategory) == (sizeof(void*) == 8 ? 56 : 0x30));
