#pragma once

#include <windows.h>    // DWORD
#include <stddef.h>     // offsetof

// __SEventGuideEnumValue (RTTI .?AU__SEventGuideEnumValue@@): the non-polymorphic POD base of
// CEventGuideManagerCore. No vptr, no ctor/dtor. Size 0x10, alignment 8 (the __int64 member forces
// 8-byte alignment, which is why the base sits at +8 in the manager, not +4). It carries the two bits
// of per-manager state the guide logic reads: the enum "state" flag and the already-shown-guide mask.
struct __SEventGuideEnumValue
{
    DWORD            nState;    // +0x00  state flag (0 default; wrappers set 0/1; special-cases cat 9/sub 4)
    DWORD            _pad04;    // +0x04  alignment padding for qwMask (never read or written)
    unsigned __int64 qwMask;    // +0x08  already-shown guide bits (guide ids 50001..50064 -> bits 0..63)
};

C_ASSERT(offsetof(__SEventGuideEnumValue, nState) == 0x00);
C_ASSERT(offsetof(__SEventGuideEnumValue, qwMask) == 0x08);
C_ASSERT(sizeof(__SEventGuideEnumValue) == 0x10);
