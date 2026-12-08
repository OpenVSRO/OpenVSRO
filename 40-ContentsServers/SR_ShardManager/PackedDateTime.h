#pragma once

#include <winsock2.h>
#include <windows.h>

// The local time packed into a DWORD (guild wars, memos, game world layers): year - 16 (low
// byte of the year, 6 bits), month << 6, day << 10, hour << 15, minute << 20, second << 26.

// PackedDateTime_GetLocal (0x43f8c0)
void PackedDateTime_GetLocal(DWORD* pdwOut);
// PackedDateTime_Compare (0x43f830): field by field from the year on; -1 when the left time is
// later, 1 when it is earlier, 0 when equal.
int PackedDateTime_Compare(const DWORD* pdwLeft, const DWORD* pdwRight);
