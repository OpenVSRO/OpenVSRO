#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SMagicItemState (8 bytes, no RTTI; name ours): a value of CIFMagicStateBoard's item-state map (keyed
// by the item id), allocated with operator new by AddItemStateMapping 0x805290 and released with free
// by RemoveItemStateMapping 0x805360. CGInterface reads the map (GetItemStateMap 0x7FDAA0).
struct SMagicItemState
{
    DWORD dwKind;          // +0x00
    DWORD dwRefItemId;     // +0x04 the item that gives the state (the map key)
};
C_ASSERT(offsetof(SMagicItemState, dwRefItemId) == 0x04);
C_ASSERT(sizeof(SMagicItemState) == 0x08);
