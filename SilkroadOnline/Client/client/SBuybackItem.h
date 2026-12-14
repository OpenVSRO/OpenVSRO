#pragma once

#include <windows.h>    // WORD, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

#include "CSOItem.h"

// SBuybackItem: an entry of the interface's transient (buy-back) item list
// (CGInterface::m_listTransientItems): a copy of the sold item followed by its stack count and two
// values. No class of its own in the binary (no RTTI, CSOItem's vtable): CGInterface::AddTransientEffect
// (0x78D900) allocates 0x1E0 bytes with operator new, constructs the CSOItem part and sets the tail; the
// destructor of the interface deletes the entries as CSOItem (~CSOItem + free).
struct SBuybackItem : public CSOItem
{
    WORD    wQuantity;          // +0x1D0 the sold stack count
    WORD    wReserved1D2;
    DWORD   dwReserved1D4;
    DWORD   dwParam1;           // +0x1D8 0 when added
    DWORD   dwParam2;           // +0x1DC 0 when added
};

C_ASSERT(offsetof(SBuybackItem, wQuantity) == (sizeof(void*) == 8 ? 536 : 0x1D0));
C_ASSERT(offsetof(SBuybackItem, dwParam1)  == (sizeof(void*) == 8 ? 544 : 0x1D8));
C_ASSERT(sizeof(SBuybackItem) == (sizeof(void*) == 8 ? 552 : 0x1E0));
