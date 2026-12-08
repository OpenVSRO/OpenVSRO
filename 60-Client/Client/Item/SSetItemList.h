#pragma once

#include <windows.h>

// SSetItemList: the member items of one set-item key (CGlobalDataManager hash +0x704, created on
// demand by CGlobalDataManager::GetOrCreateSetItemList 0x946D30 with a raw operator new(0x2C), freed
// with free by ReleaseAllData). CItemData::Parse files every set piece under its key; no RTTI, names
// ours.
struct SSetItemList
{
    enum { ITEM_COUNT = 10 };

    DWORD dwKey;                // +00 the set key (CItemData::Parse: set id << 16 | piece group)
    DWORD adwItem[ITEM_COUNT];  // +04 member item ids, 0 = free slot
};
C_ASSERT(sizeof(SSetItemList) == 0x2C);
