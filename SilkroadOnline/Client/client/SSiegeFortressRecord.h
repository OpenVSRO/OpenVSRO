#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LString / LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SSiegeFortressRecord: one row of siegefortress.txt (data type 54 of CGlobalDataManager::LoadData:
// operator new(0xB8), ctor 0x750610), filed by its ID in CGlobalDataManager's map at +0x548;
// FindMapCategoryIdByName 0x927350 matches strCodeName. No vptr, name ours; the column meanings past
// the code name wait for the users of the table. Destructor 0x750500 (via 0x750600).
struct SSiegeFortressRecord
{
    DWORD       dwID;               // +00 column 2
    LWString    strCodeName;        // +04 column 3
    LWString    strText20;          // +20 column 14
    LWString    strText3C;          // +3C column 4
    LWString    strNameStrID;       // +58 column 5: the text key of the display name
                                    //     (CGlobalDataManager::GetSiegeFortressName)
    LWString    strText74;          // +74 column 6
    BYTE        byValue90;          // +90 column 7
    BYTE        _pad91;
    WORD        wValue92;           // +92 column 8
    BYTE        byValue94;          // +94 column 9
    BYTE        byValue95;          // +95 column 10
    WORD        wValue96;           // +96 column 11
    DWORD       dwValue98;          // +98 column 12
    LString     strText9C;          // +9C column 13 (ANSI)

    // 0x750620: the row after the service column; returns dwID.
    DWORD ReadRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
};

C_ASSERT(offsetof(SSiegeFortressRecord, strCodeName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSiegeFortressRecord, strText74) == (sizeof(void*) == 8 ? 136 : 0x74));
C_ASSERT(offsetof(SSiegeFortressRecord, byValue90) == (sizeof(void*) == 8 ? 168 : 0x90));
C_ASSERT(offsetof(SSiegeFortressRecord, wValue96) == (sizeof(void*) == 8 ? 174 : 0x96));
C_ASSERT(offsetof(SSiegeFortressRecord, dwValue98) == (sizeof(void*) == 8 ? 176 : 0x98));
C_ASSERT(offsetof(SSiegeFortressRecord, strText9C) == (sizeof(void*) == 8 ? 184 : 0x9C));
C_ASSERT(sizeof(SSiegeFortressRecord) == (sizeof(void*) == 8 ? 216 : 0xB8));
