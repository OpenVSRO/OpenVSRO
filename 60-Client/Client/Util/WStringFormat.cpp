#include "WStringFormat.h"
#include <stdio.h>      // vswprintf_s
#include <stdarg.h>     // va_list
#include <string.h>     // wcslen

namespace
{
    const size_t FORMAT_BUFFER_LENGTH = 4096;
}

// 0x653A20
LWString* __cdecl FormatWString(LWString* pOut, const wchar_t* pszFormat, ...)
{
    wchar_t szBuffer[FORMAT_BUFFER_LENGTH];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_LENGTH, pszFormat, args);
    va_end(args);
    pOut->assign(szBuffer, wcslen(szBuffer));
    return pOut;
}
