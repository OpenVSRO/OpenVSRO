#pragma once

#include <windows.h>
#include <stddef.h>

// SMallItemSlotKey: where an item mall record is sold - the shop group, the tab and the slot of the
// shop window (CMallItemData +0x04, returned by the inline accessor 0x97FA70). No RTTI; name ours.
// CGInterface::SendBuyItemMallItem takes the three values of a queued purchase.
struct SMallItemSlotKey
{
    DWORD dwShopId;     // +0x00 the shop group (CIFItemMallShop +0x40C)
    BYTE  byTab;        // +0x04
    BYTE  bySlot;       // +0x05
    BYTE  abyPad06[2];  // +0x06 untouched
};

C_ASSERT(offsetof(SMallItemSlotKey, byTab)  == 0x04);
C_ASSERT(offsetof(SMallItemSlotKey, bySlot) == 0x05);
C_ASSERT(sizeof(SMallItemSlotKey) == 0x08);
