#pragma once

#include <windows.h>

// SEffectEnumNameA: the narrow twin of SEffectEnumNameW (the colour name table 0x00EC7528 only).
// No RTTI; name ours.
struct SEffectEnumNameA
{
    const char*     pszName;    // +0x00
    DWORD           dwValue;    // +0x04
};
C_ASSERT(sizeof(SEffectEnumNameA) == (sizeof(void*) == 8 ? 16 : 0x08));
