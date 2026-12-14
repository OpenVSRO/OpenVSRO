#pragma once

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>

// Quest packets contain DWORD counters. MSVC's native varargs slots are eight bytes on AMD64.
// Expand the local argument list without changing the packet or its stored counter buffer.
inline int FormatQuestCounters(wchar_t* output, size_t capacity, const wchar_t* format,
                               const DWORD* counters, BYTE count)
{
#ifdef _WIN64
    UINT_PTR arguments[256] = {};
    for (unsigned int index = 0; index < count; ++index)
        arguments[index] = counters[index];
    return vswprintf_s(output, capacity, format, reinterpret_cast<va_list>(arguments));
#else
    return vswprintf_s(output, capacity, format,
                      reinterpret_cast<va_list>(const_cast<DWORD*>(counters)));
#endif
}
