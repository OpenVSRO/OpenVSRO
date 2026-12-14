#pragma once

#include <windows.h>

#include "SFMInfo.h"

// FMInfo.h: the registry of open containers shared by every process that loads the DLL (section
// .shared, linker /SECTION:.shared,RWS; 156008 bytes = 8 + 500 * 0x138). Every CPFileManager
// container and every CWFileManager object registers its name (CreateContainer / OpenContainer)
// and unregisters it (CloseContainer); other processes read it through the GFXFMInfo export.
// FMInfo.cpp defines the table inside #pragma data_seg(".shared") with initialisers (uninitialised
// data would go to .bss instead).

enum
{
    FM_INFO_MAX = 500,
};

// 0x1003D000: ++ by RegisterFMInfo, -- by UnregisterFMInfo; never read by the DLL.
extern DWORD    g_nFMInfoCount;
// 0x1003D008
extern SFMInfo  g_FMInfo[FM_INFO_MAX];

// 0x10001B61: the first free entry (bUsed 0, or of a process that no longer runs) set up for
// pszContainerName; a record outside the table when all are used (never NULL).
SFMInfo* RegisterFMInfo(const char* pszContainerName);
// 0x10001BEE: pInfo->bUsed = 0 (pInfo may be NULL).
void UnregisterFMInfo(SFMInfo* pInfo);
