// FMInfo.cpp: the cross-process registry of open containers (FMInfo.h). The two globals live in
// the shared section .shared (linker /SECTION:.shared,RWS): every process that loads the DLL sees
// the same table. They are initialised on purpose: uninitialised data would go to .bss, not into
// the named section.

#include <string.h>

#include "FMInfo.h"

#pragma data_seg(".shared")
// 0x1003D000
DWORD   g_nFMInfoCount = 0;
// 0x1003D008
SFMInfo g_FMInfo[FM_INFO_MAX] = { 0 };
#pragma data_seg()

// 0x10001B61
SFMInfo* RegisterFMInfo(const char* pszContainerName)
{
    // Counted also when the table is full.
    ++g_nFMInfoCount;

    // BUG(GFX-002): a full table returns NULL; the callers keep it unchecked as m_pInfo and the
    // first file open dereferences it. Entries of a process that died are never freed.
    int nIndex = 0;
    while (g_FMInfo[nIndex].bUsed)
    {
        ++nIndex;
        if (nIndex >= FM_INFO_MAX)
            return NULL;
    }

    SFMInfo* pInfo = &g_FMInfo[nIndex];
    pInfo->nIndex = nIndex;
    pInfo->bUsed = 1;
    pInfo->adwReserved[0] = 0;
    pInfo->adwReserved[1] = 0;
    pInfo->qwBytesTransferred = 0;
    // BUG(GFX-003): nOpenFiles keeps the value of the previous user of the entry.
    strcpy(pInfo->szName, pszContainerName);
    GetLocalTime(&pInfo->stOpened);
    pInfo->dwProcessId = GetCurrentProcessId();
    return pInfo;
}

// 0x10001BEE
void UnregisterFMInfo(SFMInfo* pInfo)
{
    --g_nFMInfoCount;
    if (pInfo != NULL)
        pInfo->bUsed = 0;
}
