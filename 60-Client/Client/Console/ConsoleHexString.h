#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LString, LWString

// IFConsole.cpp: the hex-number parsers of the console commands.

// 0x53B830: "0x" / "0X" followed by 1..8 hex digits into *pdwValue. FALSE (nothing written) for a
// longer or shorter text, a missing prefix or a non-hex digit.
BOOL ParsePrefixedWideHexString(LWString* pstrHex, DWORD* pdwValue);

// 0x53B9B0: up to 8 hex digits (no prefix; an empty text is 0) into *pdwValue. FALSE (nothing written)
// for a longer text or a non-hex digit.
BOOL ParseHexString(const LString& strHex, DWORD* pdwValue);
