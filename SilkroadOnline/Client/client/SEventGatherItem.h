#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SEventGatherItem: one collectable letter of the CIFEventGather window (32-byte element of its
// m_items vector): the item code name (ITEM_ETC_E060823_FESTIVAL_<letter>) and how many of that
// item the inventory holds.
struct SEventGatherItem
{
    // 0x7F88E0: the code name strCode, no item counted yet.
    explicit SEventGatherItem(const LWString& strCodeName)
        : strCode(strCodeName), nCount(0)
    {
    }

    LWString strCode;   // +0x00 the item's code name
    int      nCount;    // +0x1C the stack count held (0: the letter is missing)
};

C_ASSERT(sizeof(SEventGatherItem) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SEventGatherItem, nCount) == (sizeof(void*) == 8 ? 32 : 0x1C));
