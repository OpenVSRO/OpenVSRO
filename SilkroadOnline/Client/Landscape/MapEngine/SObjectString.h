#pragma once

// SObjectString: one line of objectstring.ifo, the value of SWorld's SNamedHashMap "m_sObjString" at
// +0x2644 by the line's first (hex) number (insert 0xA28E10, map destructor 0xA17830; no RTTI, the name
// is ours). 52 bytes (map nodes 64: list links 8 + key 4 + value). Packed like SWorld: the loader
// (SWorld::LoadEnvironmentAndObjectInfo 0xA291A0) parses "%x %x %d %d %x %x %x %x" and a quoted string
// into a stack record of this layout and copies the fields into the map's value (the two bytes at
// +0x32 are not written). No reader of the map is known yet; the fields are named by the format.

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LString

#pragma pack(push, 1)

struct SObjectString
{
    LString     strText;        // +0x00 the quoted string
    DWORD       dwValue1C;      // +0x1C the second number (hex)
    WORD        wRegionId;      // +0x20 the third and fourth numbers (decimal): their low bytes as x | z << 8
    DWORD       dwValue22;      // +0x22 the fifth number (hex)
    DWORD       dwValue26;      // +0x26 the sixth (hex)
    DWORD       dwValue2A;      // +0x2A the seventh (hex)
    float       fValue2E;       // +0x2E the eighth, the bits of a float in hex
    WORD        w32;            // +0x32 not written by the loader
};

#pragma pack(pop)

C_ASSERT(offsetof(SObjectString, dwValue1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SObjectString, wRegionId) == (sizeof(void*) == 8 ? 36 : 0x20));
C_ASSERT(offsetof(SObjectString, dwValue22) == (sizeof(void*) == 8 ? 38 : 0x22));
C_ASSERT(offsetof(SObjectString, dwValue26) == (sizeof(void*) == 8 ? 42 : 0x26));
C_ASSERT(offsetof(SObjectString, dwValue2A) == (sizeof(void*) == 8 ? 46 : 0x2A));
C_ASSERT(offsetof(SObjectString, fValue2E) == (sizeof(void*) == 8 ? 50 : 0x2E));
C_ASSERT(offsetof(SObjectString, w32) == (sizeof(void*) == 8 ? 54 : 0x32));
C_ASSERT(sizeof(SObjectString) == (sizeof(void*) == 8 ? 56 : 52));
