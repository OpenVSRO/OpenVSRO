#pragma once

#include <windows.h>

// A byte string: the stream comes FIRST, the length second (recovered from 0xB41AA0 / 0xB41EF0,
// which read the ifDescr stream at varbind+0x0C and its length at varbind+0x10).
struct SSnmpOctetString
{
    BYTE* stream;            // +0x00
    ULONG length;            // +0x04
};

C_ASSERT(sizeof(SSnmpOctetString) == (sizeof(void*) == 8 ? 16 : 0x08));
