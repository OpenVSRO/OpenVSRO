#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SKeyOptionEntry: one hotkey of the hotkey page of the option window (CNIFOption, an array of 33 at
// +0x12A0), shown by a CNIFKeyOptionSlot. 0x24 bytes.
struct SKeyOptionEntry
{
    // 0x5F8F40: not picked, no key.
    SKeyOptionEntry() : dwSelected(0), dwVirtualKey(0) {}

    DWORD    dwSelected;        // +0x00 the row is the one being rebound
    DWORD    dwVirtualKey;      // +0x04 the bound key (a VK_ code, 0 for none)
    LWString strName;           // +0x08 the command's name
};
C_ASSERT(sizeof(SKeyOptionEntry) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SKeyOptionEntry, dwVirtualKey) == 0x04);
C_ASSERT(offsetof(SKeyOptionEntry, strName)      == 0x08);
