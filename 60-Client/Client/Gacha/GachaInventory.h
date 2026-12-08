#pragma once

#include <windows.h>

// The gacha operator's coin test (a free function next to the IFGhaCha.cpp code; caller
// CIF_NPCTalk::OnSelectOption).

// 0x745AB0: a valid item of TypeID 3/3/14/2 (not bionic; the gacha coin) is in the inventory.
BOOL HasGachaCoinInInventory();
