#pragma once

#include <windows.h>          // DWORD

// SDurabilityErrEntry: the 8-byte element of CIFDurabilityErr's list (+0x38C, 16-byte nodes). No live
// code of the client fills the list (its only producer, 0x8120D0, is dead), so the two dwords keep
// neutral names.
struct SDurabilityErrEntry
{
    DWORD dwValue0;   // +0x00
    DWORD dwValue4;   // +0x04
};

C_ASSERT(sizeof(SDurabilityErrEntry) == 8);
