#pragma once

// SpecialItemSet.h: the set of "special" item ids (quest, tutorial, event items ...) the item loader
// fills (CItemData::Parse) and the slot help / stall code tests. The client twin of the server's
// RefObjItem_GetSpecialItemIDSet / RefObjItem::RegisterSpecialItem.

#include <windows.h>

#include "BSLib/PoolStl.h"      // LHashSet, LString

typedef LHashSet<DWORD>::Type SpecialItemIdSet;

// 0x67CF30: the function-static set (object 0xEEA49C, guard 0xEEA4C4, atexit 0xD7C2D0).
SpecialItemIdSet& GetSpecialItemSet();

// 0x9756A0 (set in ecx, stdcall arguments): insert dwItemId when the type word is a 3/3/8 or 3/2 item
// or a 3/1/13 one, or when the code name starts with one of the special prefixes.
void RegisterSpecialItem(SpecialItemIdSet& setId, DWORD dwItemId, const WORD* pwTypeWord,
                         const LString& strCodeName);
