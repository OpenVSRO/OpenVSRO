#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SInvitation: an element of CCharacterDependentData::m_listInvitations (operator new 0x48, built
// inline by AddInvitation 0x993230). Destructor 0x98B160 (the two names).
struct SInvitation
{
    SInvitation() : dwValue00(0), byValue04(0), byValue24(0), byValue25(0), dwValue28(0) {}

    DWORD    dwValue00;         // +0x00
    BYTE     byValue04;         // +0x04
    BYTE     abyReserved05[3];
    LWString strName;           // +0x08
    BYTE     byValue24;         // +0x24
    BYTE     byValue25;         // +0x25
    BYTE     abyReserved26[2];
    DWORD    dwValue28;         // +0x28
    LWString strText;           // +0x2C
};
C_ASSERT(sizeof(SInvitation) == (sizeof(void*) == 8 ? 80 : 0x48));
C_ASSERT(offsetof(SInvitation, strName)   == 0x08);
C_ASSERT(offsetof(SInvitation, byValue24) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SInvitation, dwValue28) == (sizeof(void*) == 8 ? 44 : 0x28));
C_ASSERT(offsetof(SInvitation, strText) == (sizeof(void*) == 8 ? 48 : 0x2C));
