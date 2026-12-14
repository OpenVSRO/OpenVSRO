#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"              // LVector

// The equipment the ghost-user cheat gives one ghost (a stack object of SpawnGhostUsers 0x8AD030, filled by
// BuildRandomCharacterEquipment 0x8ACE90 / AppendNamedEquipment 0x8AC500): the item ids and, per item, its
// plus value (assert texts "EuqipRefs" / "OpLevels"). No RTTI; name ours.
struct SGhostEquipment
{
    LVector<DWORD>::Type vecEquipRefs;  // +0x00 ref item ids
    LVector<BYTE>::Type  vecOpLevels;   // +0x10 plus value per item (0..9)
};
C_ASSERT(offsetof(SGhostEquipment, vecOpLevels) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(SGhostEquipment) == (sizeof(void*) == 8 ? 48 : 0x20));
