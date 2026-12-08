#pragma once

// TextUtil.h: free string helpers of the client's text code (0x8C1350 .. 0x8C1FB0, around the client's
// StringCheck.cpp). No owner class in the binary; the file name is ours.

#include <windows.h>
#include "BSLib/PoolStl.h"      // LString / LWString

// 0x8C1350 (cdecl): insert ',' every nGroupDigits digits from the right into a decimal wide string.
void InsertThousandsSeparators(LWString* pText, int nGroupDigits);
// (0x8C1660 AssignLowercase is part of the client's StringCheck.cpp: StringChecker/StringCheck.h.)
// 0x8C16B0 (cdecl): *pstrOut = psz with A..Z lower-cased; the two bytes of a double-byte character
// are copied unchanged.
void LowercaseMultibyteString(LString* pstrOut, const char* psz);
// 0x8C14F0 (cdecl): strText with every strFind replaced by strReplace (the search goes on after the
// inserted text).
LWString WStringReplaceAll(const LWString& strText, const LWString& strFind, const LWString& strReplace);
// 0x8C15E0 (cdecl): strText with the double quote, the apostrophe and the semicolon replaced by spaces (names sent to the server).
LWString SanitizeQuotesAndSemicolon(const LWString& strText);
// 0x8C1B40 (cdecl): nValue in decimal, ',' every nGroupDigits digits (0: none); *pdwColor (when given)
// the gold colour of the amount.
LWString FormatInt(int nValue, int nGroupDigits, DWORD* pdwColor);
// 0x8C1D50 (cdecl): FormatInt of a 64-bit value, into *pOut. Returns pOut.
LWString* FormatInt64Grouped(LWString* pOut, __int64 nValue, int nGroupDigits, DWORD* pdwColor);
// 0x8C1FB0 (__stdcall): *pLeft orders before *pRight, a..z compared as A..Z (the shorter first when
// one is the other's start).
bool __stdcall WStringLessNoCase(const LWString* pLeft, const LWString* pRight);
