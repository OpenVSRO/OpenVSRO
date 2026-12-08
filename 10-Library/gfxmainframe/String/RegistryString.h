#pragma once

// RegistryString.h: the registry helpers of gfxmainframe (sro_client 0xBB78C0 / 0xBB7930 / 0xBB79D0; no
// names in the binary, names and the defining file ours: RegistryString.cpp). CPSTitle keeps the
// last server name with them.

#include <windows.h>

// 0xBB78C0: the REG_DWORD value pszValue of hRoot\pszKey (created when missing) set to dwValue. Nonzero
// on success. (The original is declared variadic and reads the DWORD from its argument list.)
int WriteRegistryDword(HKEY hRoot, const char* pszKey, const char* pszValue, DWORD dwValue);
// 0xBB7930: the REG_SZ value pszValue of hRoot\pszKey into pData when it fits *pcbData bytes; *pcbData
// becomes its size either way. Nonzero on success.
int ReadRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, BYTE* pData, DWORD* pcbData);
// 0xBB79D0: the REG_SZ value pszValue of hRoot\pszKey (created when missing) set to the string pData
// (its length without the terminator). Nonzero on success.
int WriteRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, const BYTE* pData);
