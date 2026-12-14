#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LList, LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SMagicOptionAssign: one row of magicoptionassign.txt (data type 66 of CGlobalDataManager::LoadData:
// operator new(0x10), ctor 0x97ACA0, Read 0x97ACC0), appended to CGlobalDataManager's list at
// +0x620. No vptr, name ours. Freed by ReleaseAllData.
struct SMagicOptionAssign
{
    // 0x97ACC0: the three key columns, then every further column that is not empty and not "xxx"
    // (through SetRefDataString) up to the end of the row. Always TRUE.
    BOOL Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    BYTE                    abyKey[3];      // +00 columns 2..4
    BYTE                    byPad03;
    LList<LWString>::Type   listOptions;    // +04 the magic option code names
};

C_ASSERT(offsetof(SMagicOptionAssign, listOptions) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SMagicOptionAssign) == (sizeof(void*) == 8 ? 24 : 0x10));
