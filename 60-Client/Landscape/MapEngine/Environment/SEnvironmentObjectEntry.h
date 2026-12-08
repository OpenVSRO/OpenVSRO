#pragma once

// SEnvironmentObjectEntry: one object placed by SWorld::RegisterWorldObject (0xA284D0) in the list of
// its region's SEnvironmentGroup (no RTTI, the name is ours). 36 bytes (list node 44 bytes, buy-node
// 0xA04FD0), packed like SWorld: the 30-byte placement record SWorld::LoadRegionCache (0xA361B0)
// turns into an object of the region, the caller's key and a word RegisterWorldObject does not write
// (the stack copy leaves it undefined; the port zeroes it).

#include <windows.h>

#include "Landscape/MapEngine/MapObject/SMapObjectRecord.h"

#pragma pack(push, 1)

struct SEnvironmentObjectEntry
{
    SMapObjectRecord    record;     // +0x00 wObjectId: only the cell bits (the loader numbers them)
    DWORD               dwKey;      // +0x1E the caller's key (-1 for 0)
    WORD                w22;        // +0x22
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SEnvironmentObjectEntry, dwKey) == 0x1E);
C_ASSERT(sizeof(SEnvironmentObjectEntry) == 0x24);
