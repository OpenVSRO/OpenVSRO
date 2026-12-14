#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SItemOptMagicEntry (0x24): one row of the second form of refmagicoptbyitemoptleveldata (data type
// 76 of CGlobalDataManager::LoadData: a local, ctor 0x8EC790 / dtor 0x668A50), appended by value to
// the SItemOptLevelRecord of column 2 (element destructor 0x8BFDA0). No vptr, name ours; the
// column meanings wait for the users of the table.
struct SItemOptMagicEntry
{
    WORD        wValue00;       // +00 column 3
    WORD        wValue02;       // +02 column 4
    BYTE        byValue04;      // +04 column 5
    BYTE        abyPad05[3];
    LWString    strText08;      // +08 column 6
};

C_ASSERT(offsetof(SItemOptMagicEntry, strText08) == 8);
C_ASSERT(sizeof(SItemOptMagicEntry) == (sizeof(void*) == 8 ? 40 : 0x24));
