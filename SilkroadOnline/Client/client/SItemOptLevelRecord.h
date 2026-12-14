#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

#include "BSLib/PoolStl.h"                  // LVector, LWString
#include "client/SItemOptMagicEntry.h"

// SItemOptLevelRecord: the record of CGlobalDataManager's map at +0x678 (one per column 2 of
// refskillbyitemoptleveldata, data type 74 of LoadData: operator new(0x3C), ctor 0x8C0570; destructor
// 0x8C0420). The two forms of refmagicoptbyitemoptleveldata (data types 75 / 76) append to it. No
// vptr, name ours.
struct SItemOptLevelRecord
{
    LVector<DWORD>::Type                vecValueIds;    // +00 column 3 of data type 75
    LVector<SItemOptMagicEntry>::Type   vecEntries;     // +10 the rows of data type 76
    LWString                            strText20;      // +20 filled by no ported body
};

C_ASSERT(offsetof(SItemOptLevelRecord, vecEntries) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SItemOptLevelRecord, strText20)  == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(SItemOptLevelRecord) == (sizeof(void*) == 8 ? 80 : 0x3C));
