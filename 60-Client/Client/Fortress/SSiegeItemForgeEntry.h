#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

// SSiegeItemForgeEntry: one row of siegefortressitemforge.txt (data type 58 of
// CGlobalDataManager::LoadData: operator new(0x18), plain values after the service column; freed
// with free by SSiegeItemForgeRecord::ClearEntries). Filed under its item in the record of its
// fortress. No vptr, name ours; the price / GP / time meanings from CIFSlotWithHelp::AppendItemPriceInfo 0x6784A0.
struct SSiegeItemForgeEntry
{
    DWORD   dwFortressID;   // +00 column 2 (the record's key)
    DWORD   dwItemID;       // +04 column 3 (the entry's key)
    __int64 n64MakePrice;   // +08 column 4 (an int, sign-extended): the gold the forge costs
    DWORD   dwMakeGP;       // +10 column 5: the guild points it costs
    DWORD   dwMakeMinutes;  // +14 column 6: the forge time in minutes
};

C_ASSERT(offsetof(SSiegeItemForgeEntry, n64MakePrice) == 0x08);
C_ASSERT(sizeof(SSiegeItemForgeEntry) == 0x18);
