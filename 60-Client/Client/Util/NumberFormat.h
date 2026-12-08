#pragma once

#include <windows.h>
#include <stddef.h>   // size_t

// 0xBAA2A0 (__cdecl; name ours, the source file is not named in the binary): write dwValue in base
// nRadix into the nSize-byte buffer pszOut (the last byte the terminator). Without grouping the digits
// are left-aligned (nPadMode 0), left-aligned with trailing blanks (1), right-aligned with leading blanks
// (2) or right-aligned with leading zeros (3); bGrouping inserts a ',' every three digits. FALSE only for
// nSize 0; a value too long for the buffer keeps its low digits.
BOOL FormatUnsignedNumber(DWORD dwValue, char* pszOut, int nRadix, size_t nSize, char nPadMode, char bGrouping);
