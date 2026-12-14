#pragma once

// SObjExtInfo: one line of objext.ifo, the value of SWorld's hash map "m_sObjExtInfo" at +0x261C (by the
// placement key: object id | region << 16; insert 0xA28CF0, destructor 0xA06D50; no RTTI, the name is
// ours). 56 bytes (map nodes 68: list links 8 + key 4 + value): the two quoted strings of the line.
// SMapDungeon::EnsureResource (0xA39240) finds the dungeon block of a placed dungeon by strBlockName.

#include <windows.h>

#include "BSLib/PoolStl.h"   // LString

struct SObjExtInfo
{
    LString     strName;        // +0x00 the first quoted string
    LString     strBlockName;   // +0x1C the dungeon block's name (IDungeonObj::FindBlockByName)
};

C_ASSERT(FIELD_OFFSET(SObjExtInfo, strBlockName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(SObjExtInfo) == (sizeof(void*) == 8 ? 64 : 56));
