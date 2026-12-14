#pragma once

#include <windows.h>

// SEffectEnumNameW: one {name, value} row of the effect enum name tables (EffectEnumTables.cpp,
// 0x00EC6D20..0x00EC7527); a table ends with a NULL name. No RTTI; name ours.
struct SEffectEnumNameW
{
    const wchar_t*  pszName;    // +0x00
    DWORD           dwValue;    // +0x04
};
C_ASSERT(sizeof(SEffectEnumNameW) == (sizeof(void*) == 8 ? 16 : 0x08));
