#pragma once

// StringConvert.h: ANSI (code page 0) <-> wide conversion helpers of the client (free functions,
// sro_client 0x4FC700..0x4FC9C9, obj range of FTPRuntimeTexture.cpp in files.tsv; no names in
// the binary, function names ours). Used by the data loaders and many interface windows.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString

// 0x4FC870: converts psz into *pstrOut (resized to the converted length first). Returns the
// length; a failed conversion leaves the string empty and returns 0 (the original resizes to
// 0xFFFFFFFF characters, length_error).
int WideToMulti(LPCWSTR psz, LString* pstrOut);
// 0x4FC700: the ANSI twin of WideToMulti: converts psz into *pstrOut (resized first). Returns the
// length (0 and an empty string when the conversion fails).
int MultiToWide(LPCSTR psz, LWString* pstrOut);
// 0x4FC780
LWString MultiToLWString(LPCSTR psz);
// 0x4FC7F0
LWString MultiToLWString(const LString& str);
// 0x4FC8E0
LString WideToLString(LPCWSTR psz);
// 0x4FC950
LString WideToLString(const LWString& str);
// 0x4FC9D0: the UTF-8 twin of WideToMulti (code page 65001): converts psz into *pstrOut (resized
// first, the second call has room for the characters only). Returns the length (0 and an empty
// string when the conversion fails).
int WideToUtf8(LPCWSTR psz, LString* pstrOut);
// 0x4FCB20: the UTF-8 twin of MultiToWide: converts psz into *pstrOut. Returns the length (0 and
// an empty string when the conversion fails).
int Utf8ToWide(LPCSTR psz, LWString* pstrOut);
// 0x4FCB90: the UTF-8 text psz converted (code page 65001); the length comes from a first counting
// call.
LWString Utf8ToLWString(LPCSTR psz);
