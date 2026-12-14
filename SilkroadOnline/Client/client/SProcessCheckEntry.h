#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LString

// One entry of the client's process check list (0x20 bytes; no RTTI, name ours). The list is walked one
// entry per call by the checker 0xB3F7C0 (no references in the binary): an entry of kind 1 asks whether a
// process whose executable name contains strName is running (0xB3EF30, Toolhelp32 snapshot).
struct SProcessCheckEntry
{
    BYTE    byKind;     // +0x00  1: a running-process name check
    LString strName;    // +0x04
};
C_ASSERT(offsetof(SProcessCheckEntry, strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SProcessCheckEntry) == (sizeof(void*) == 8 ? 40 : 0x20));
