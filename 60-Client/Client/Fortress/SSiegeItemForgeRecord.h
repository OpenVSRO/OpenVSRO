#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

#include "BSLib/PoolStl.h"                  // LVector / LMap
#include "SSiegeItemForgeEntry.h"

// SSiegeItemForgeRecord: one fortress's record of siegefortressitemforge.txt (data type 58 of
// CGlobalDataManager::LoadData: operator new(0x2C), ctor 0x752CF0). Filed in CGlobalDataManager's
// map at +0x59C. No vptr, name ours. Destructor 0x752B50 (index DestroyTableContainers): ClearEntries,
// then the containers. The item IDs are split by the item's TypeID (3/3/3/2 or not).
struct SSiegeItemForgeRecord
{
    LVector<DWORD>::Type                        vecItemIds;         // +00 the other items
    LVector<DWORD>::Type                        vecTypeId3332Ids;   // +10 the TypeID 3/3/3/2 items
    LMap<DWORD, SSiegeItemForgeEntry*>::Type    mapEntries;         // +20 owned entries by item ID

    ~SSiegeItemForgeRecord()
    {
        ClearEntries();
    }

    // 0x752800: free every entry, empty the map.
    void ClearEntries()
    {
        for (LMap<DWORD, SSiegeItemForgeEntry*>::Type::iterator it = mapEntries.begin();
             it != mapEntries.end(); ++it)
            delete it->second;
        mapEntries.clear();
    }

    // 0x752770 (index InsertKeyValue): file pEntry under dwItemID (a second entry of an item is not
    // filed).
    void InsertEntry(DWORD dwItemID, SSiegeItemForgeEntry* pEntry)
    {
        mapEntries.insert(std::make_pair(dwItemID, pEntry));
    }
    // 0x7527A0 (index FindRecipe): the entry of the item dwItemID; NULL if none.
    SSiegeItemForgeEntry* FindEntry(DWORD dwItemID)
    {
        LMap<DWORD, SSiegeItemForgeEntry*>::Type::iterator it = mapEntries.find(dwItemID);
        return it != mapEntries.end() ? it->second : NULL;
    }
    // 0x752A20 / 0x752A30
    void AddItemId(DWORD dwItemID)
    {
        vecItemIds.push_back(dwItemID);
    }
    void AddTypeId3332ItemId(DWORD dwItemID)
    {
        vecTypeId3332Ids.push_back(dwItemID);
    }
    // 0x752D80 (index SortIdVectorsByKey; CIFFortressMakeItemWnd::SetModeAndFillTabs): both id lists
    // re-ordered by the items' first required level (stable: equal levels keep their order).
    void SortItemIdsByLevel();
};

C_ASSERT(offsetof(SSiegeItemForgeRecord, vecTypeId3332Ids) == 0x10);
C_ASSERT(offsetof(SSiegeItemForgeRecord, mapEntries) == 0x20);
C_ASSERT(sizeof(SSiegeItemForgeRecord) == 0x2C);
