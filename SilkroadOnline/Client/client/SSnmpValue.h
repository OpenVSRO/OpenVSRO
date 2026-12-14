#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "USnmpValue.h"

struct SSnmpValue
{
    BYTE       asnType;      // +0x00 (varbind+0x08)
    USnmpValue value;        // +0x04 (varbind+0x0C)
    DWORD      dwFlags;      // +0x0C (varbind+0x14) nonzero: the string stream is GlobalFree'd
};

C_ASSERT(sizeof(SSnmpValue) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SSnmpValue, value) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSnmpValue, dwFlags) == (sizeof(void*) == 8 ? 24 : 0x0C));
