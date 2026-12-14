#pragma once

// SEnvironmentInfo: the 0x88-byte name block of an environment (no RTTI; the name is ours). Its
// constructor 0x84B0A0 empties the two strings (the texts are left as they are) and its destructor
// 0x84B0D0 frees them. SEnvironmentRecord (environment.ifo) starts with the same block: its destructor
// 0xA08D20 calls 0x84B0D0 for its first 0x88 bytes. CPSMission keeps an array of ten (0x00EED870
// +0x130, `new[]` with the element count in front); only the first gets a group name.

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"              // LString

struct SEnvironmentInfo
{
    // 0x84B0A0: both strings empty; the texts are not touched.
    SEnvironmentInfo() {}
    // 0x84B0D0: the strings' own destructors (compiler generated).

    LString strName;        // +0x00
    char    achText1C[40];  // +0x1C
    char    achText44[40];  // +0x44
    LString strGroup;       // +0x6C
};

C_ASSERT(offsetof(SEnvironmentInfo, strName)   == 0);
C_ASSERT(offsetof(SEnvironmentInfo, achText1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SEnvironmentInfo, achText44) == (sizeof(void*) == 8 ? 72 : 0x44));
C_ASSERT(offsetof(SEnvironmentInfo, strGroup)  == (sizeof(void*) == 8 ? 112 : 0x6C));
C_ASSERT(sizeof(SEnvironmentInfo) == (sizeof(void*) == 8 ? 144 : 0x88));
