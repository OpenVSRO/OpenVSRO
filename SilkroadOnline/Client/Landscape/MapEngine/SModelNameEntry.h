#pragma once

// SModelNameEntry: one entry of SWorld's object name table "m_sObjectInfo" (the vector at
// SWorld+0x272D; no RTTI, the name is ours): object.ifo's lines (flags in hex, the lowercased quoted
// name; SWorld::LoadEnvironmentAndObjectInfo 0xA291A0). SWorld::RegisterWorldObject (0xA284D0) appends
// a name it does not find (case-insensitively) and files the placement under the entry's index. The
// low byte of the flags goes to the instances (SMapObjectRecord::byNameFlags). 32 bytes (element
// destroy loop 0xA05510: the string at +0).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LString

struct SModelNameEntry
{
    LString     strName;    // +0x00 the object's code name
    DWORD       dwFlags;    // +0x1C object.ifo's flags (SMapObjectRecord::NAME_*); 0 when RegisterWorldObject adds it
};

C_ASSERT(sizeof(SModelNameEntry) == (sizeof(void*) == 8 ? 40 : 0x20));
