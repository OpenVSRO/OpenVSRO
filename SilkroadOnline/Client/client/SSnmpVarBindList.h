#pragma once

#include <windows.h>
#include "SSnmpVarBind.h"

// The list handed to SnmpExtensionQuery: the array and its count.
struct SSnmpVarBindList
{
    SSnmpVarBind* pList;     // +0x00
    UINT          count;     // +0x04
};

C_ASSERT(sizeof(SSnmpVarBindList) == (sizeof(void*) == 8 ? 16 : 0x08));
