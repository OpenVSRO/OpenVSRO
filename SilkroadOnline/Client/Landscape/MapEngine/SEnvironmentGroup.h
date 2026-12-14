#pragma once

// SEnvironmentGroup: the objects SWorld::RegisterWorldObject placed in one region (no RTTI, the name
// is ours). SWorld keeps one per region id in the hash map at +0x7B60 (operator new(13) in
// RegisterWorldObject 0xA284D0 and SetEnvironmentGroupEnabled 0xA28820). Packed like SWorld.

#include <windows.h>

#include "BSLib/PoolStl.h"                  // LList
#include "SEnvironmentObjectEntry.h"

#pragma pack(push, 1)

struct SEnvironmentGroup
{
    SEnvironmentGroup() : bEnabled(0) {}

    BYTE                                        bEnabled;   // +0x00 SetEnvironmentGroupEnabled
    LList<SEnvironmentObjectEntry>::Type        listObjects;// +0x01
};

#pragma pack(pop)

C_ASSERT(sizeof(SEnvironmentGroup) == (sizeof(void*) == 8 ? 17 : 13));
