#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SMagicOptGroupRecord: one row of refmagicoptgroup.txt (data type 91 of CGlobalDataManager::LoadData:
// operator new(0x70), ctor 0x97B3C0), filed by its ID in CGlobalDataManager's multimap at +0x72C. No
// vptr, name ours; the column meanings wait for the users of the table. Destructor 0x97B2F0 (via
// 0x97B370): the two-string array, then the string at +0.
struct SMagicOptGroupRecord
{
    enum { PARAM_COUNT = 2 };

    LWString    strCodeName;                // +00 column 4
    DWORD       dwID;                       // +1C column 2 (the key)
    DWORD       dwValue20;                  // +20 column 3
    DWORD       dwValue24;                  // +24 column 5
    DWORD       dwValue28;                  // +28 column 6
    DWORD       dwValue2C;                  // +2C column 7
    DWORD       adwParam[PARAM_COUNT];      // +30 columns 8 / 10
    LWString    astrParam[PARAM_COUNT];     // +38 columns 9 / 11

    // 0x97AEB0: the row after the service column; returns dwID.
    DWORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
};

C_ASSERT(offsetof(SMagicOptGroupRecord, dwID)      == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SMagicOptGroupRecord, adwParam)  == (sizeof(void*) == 8 ? 52 : 0x30));
C_ASSERT(offsetof(SMagicOptGroupRecord, astrParam) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(sizeof(SMagicOptGroupRecord) == (sizeof(void*) == 8 ? 128 : 0x70));
