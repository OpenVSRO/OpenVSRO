#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GFXFileManager/FileManager.h"

// GFXFileManager.h: the exports of GFXFileManager.dll. The DLL creates and releases the
// IFileManager objects (FileManager.h); dwType 1 = pack files (CPFileManager), 2 = the plain
// file system (CWFileManager). All three return 0 (eax; the callers ignore it).

struct SFMInfo;

// Ordinal 1 (0x10001A5B): *ppObject = the new manager, or NULL for another dwType or when
// dwVersion is not GFXDLL_INTERFACE_VERSION (message box).
typedef int (__stdcall* PFN_GFXDLL_CREATE_OBJECT)(DWORD dwType, IFileManager** ppObject,
                                                  DWORD dwVersion);
// Ordinal 2 (0x10001B02): deletes a manager of type 1 or 2 (its slot 55 destructor).
typedef int (__stdcall* PFN_GFXDLL_RELEASE_OBJECT)(IFileManager* pObject);
// Ordinal 3 (0x10001B25): entry nIndex of the DLL's cross-process container registry (0x138
// bytes, gfx/GFXFileManager/SFMInfo.h) into *pOut, zeroed when the entry is unused; nIndex is not
// checked (0..499).
typedef int (__stdcall* PFN_GFXFMINFO)(SFMInfo* pOut, int nIndex);

enum
{
    GFXDLL_INTERFACE_VERSION    = 0x1007,   // IFileManager::GetVersion / CheckVersion
};
