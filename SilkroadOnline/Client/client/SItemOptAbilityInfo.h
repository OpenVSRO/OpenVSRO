#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LString, LWString

// SItemOptAbilityInfo (0x9C): the text part of an SItemOptAbilityRecord (+0x38). Same layout as
// SMasteryRecord (Data/MasteryData.h): the two share the destructor body 0x8BFB70 (identical code
// folding). No ported body fills it (the record's constructor 0x8C0480 zeroes it after building its
// strings); member names are placeholders by type and offset.
struct SItemOptAbilityInfo
{
    int         nValue00;       // +00
    LWString    strText04;      // +04
    int         nValue20;       // +20
    LWString    strText24;      // +24
    LWString    strText40;      // +40
    int         nValue5C;       // +5C
    BYTE        abyValue60[4];  // +60
    LString     strText64;      // +64
    LString     strText80;      // +80
};

C_ASSERT(offsetof(SItemOptAbilityInfo, strText24) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SItemOptAbilityInfo, strText64) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(sizeof(SItemOptAbilityInfo) == (sizeof(void*) == 8 ? 184 : 0x9C));
