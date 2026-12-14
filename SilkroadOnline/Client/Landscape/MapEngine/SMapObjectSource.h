#pragma once

// SMapObjectSource: the creation arguments SWorld's object and dungeon caches pass to their makers
// (SRefCacheEx::AcquireNew -> SWorld::CreateMapObject 0xA33530 / CreateMapDungeon 0xA335B0; no RTTI,
// the name is ours). Built on the stack by the region loader 0xA361B0 and RebuildObjectCacheAssociations
// 0xA1B550: the record's name index and the record (NULL: nothing to copy). The makers write the name
// entry's flags into the caller's record before they copy it.

#include <windows.h>

#include "SMapObjectRecord.h"

struct SMapObjectSource
{
    DWORD               dwNameIndex;    // +0x00 bit 31: no name
    SMapObjectRecord*   pRecord;        // +0x04
};

C_ASSERT(sizeof(SMapObjectSource) == (sizeof(void*) == 8 ? 16 : 8));
