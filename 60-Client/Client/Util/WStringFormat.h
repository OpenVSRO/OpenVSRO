#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"      // LWString

// 0x653A20 (free, cdecl; index FormatWString): the printf-style text of pszFormat (at most 4095
// characters) into *pOut; returns pOut. The original builds *pOut in place (a returned LWString);
// the callers here pass a constructed string, so it is assigned.
LWString* __cdecl FormatWString(LWString* pOut, const wchar_t* pszFormat, ...);
