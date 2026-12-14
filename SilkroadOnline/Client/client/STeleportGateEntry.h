#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString

// STeleportGateEntry (no RTTI; name ours): one element of CITeleportGate::m_entries (+0x354). The gate's
// own code only constructs and destroys the vector (element destructor range 0x9E9E60 frees the
// string); no writer is known yet, so the dword keeps its offset name.
struct STeleportGateEntry
{
    LString strName;      // +0x00
    DWORD   dwValue1C;    // +0x1C
};

C_ASSERT(offsetof(STeleportGateEntry, dwValue1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(STeleportGateEntry) == (sizeof(void*) == 8 ? 40 : 0x20));
