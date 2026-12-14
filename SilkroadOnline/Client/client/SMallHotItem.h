#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString

// SMallHotItem: one row of the ITEMMALL_HOTITEM_LIST section of mallitemmenulistdata.txt (data type
// 85 of CGlobalDataManager::LoadData 0x952890: operator new(0x20), string init 0x8EC8A0). Filed
// under the row's group number in CGlobalDataManager's map at +0x4AC. No vptr, name ours.
struct SMallHotItem
{
    DWORD       dwValue;        // +00 the second number column
    LWString    strCodeName;    // +04 the text column after it
};

C_ASSERT(sizeof(SMallHotItem) == (sizeof(void*) == 8 ? 40 : 0x20));
