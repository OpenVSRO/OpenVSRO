#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString

// SStructNameRecord: the structure record of an event zone (CGlobalDataManager's map at +0x584, one
// per eventzonedata.txt row of data type 55 of LoadData: operator new(0x94), ctor 0x9018C0;
// destructor 0x8EC200). CGlobalDataManager::FindStructure (0x938A10) returns it; CICATStruct's
// debug line resolves its name key. No ported body fills it after the constructor (the values are
// set elsewhere); no vptr, name ours.
struct SStructNameRecord
{
    // 0x9018C0: the strings empty, the values zero.
    SStructNameRecord()
        : byValue18(0)
        , dwValue1C(0)
        , wValue20(0)
        , wPad22(0)
    {
        for (int i = 0; i < 6; ++i)
            adwValue00[i] = 0;
        abyPad19[0] = abyPad19[1] = abyPad19[2] = 0;
    }

    DWORD     adwValue00[6];       // +0x00 .. +0x17
    BYTE      byValue18;           // +0x18
    BYTE      abyPad19[3];
    DWORD     dwValue1C;           // +0x1C
    WORD      wValue20;            // +0x20
    WORD      wPad22;
    LWString  strNameKey;          // +0x24 key into the name text table
    LWString  strText40;           // +0x40
    LWString  strText5C;           // +0x5C
    LWString  strText78;           // +0x78
};

C_ASSERT(offsetof(SStructNameRecord, wValue20) == 32);
C_ASSERT(offsetof(SStructNameRecord, strNameKey) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SStructNameRecord, strText78) == (sizeof(void*) == 8 ? 136 : 0x78));
C_ASSERT(sizeof(SStructNameRecord) == (sizeof(void*) == 8 ? 168 : 0x94));
