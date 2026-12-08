#pragma once

#include <windows.h>   // BYTE, DWORD
#include <stddef.h>    // offsetof

#include "BSLib/PoolStl.h"   // LWString

// SServerNotice: the 8-byte notice record the client-network interface (0x0115B0C0, vtable slot 29)
// fills for CPSOuterInterface::HandleDisconnect, formatted by FormatTimeNoticeMessage (0x84A7F0).
// byType 0..2 are formatted; byKind 1/2 = dwValue is a __time32_t (date + time text), 3/4 = a number in
// a string-table format, 5/6 = a number in two fixed formats.
struct SServerNotice
{
    BYTE  byType;    // +0x00
    BYTE  byKind;    // +0x01
    WORD  wPad02;    // +0x02 (not written)
    DWORD dwValue;   // +0x04 time32 or count, by byKind
};
C_ASSERT(sizeof(SServerNotice) == 8);
C_ASSERT(offsetof(SServerNotice, byKind)  == 0x01);
C_ASSERT(offsetof(SServerNotice, dwValue) == 0x04);

// 0x84A7F0 (cdecl; SServerNotice.cpp): the text of pNotice -- the expiry date and time, the remaining
// points, or the free-user limit; empty for any other type / kind.
LWString FormatTimeNoticeMessage(const SServerNotice* pNotice);
