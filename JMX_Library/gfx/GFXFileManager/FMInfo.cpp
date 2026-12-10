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
    if (!pszContainerName)
        return NULL;
    size_t nNameLength = strlen(pszContainerName);
    if (nNameLength >= sizeof(g_FMInfo[0].szName))
        return NULL;

    int nIndex = 0;
    while (g_FMInfo[nIndex].bUsed)
    {
        ++nIndex;
        if (nIndex >= FM_INFO_MAX)
            return NULL;
    }

    SFMInfo* pInfo = &g_FMInfo[nIndex];
    pInfo->nIndex = nIndex;
    pInfo->nOpenFiles = 0;
    pInfo->szName[0] = '\0';
    pInfo->adwReserved[0] = 0;
    pInfo->adwReserved[1] = 0;
    pInfo->qwBytesTransferred = 0;
    memcpy(pInfo->szName, pszContainerName, nNameLength + 1);
    GetLocalTime(&pInfo->stOpened);
    pInfo->dwProcessId = GetCurrentProcessId();
    pInfo->bUsed = 1;
    ++g_nFMInfoCount;
    return pInfo;
}

// 0x10001BEE
void UnregisterFMInfo(SFMInfo* pInfo)
{
    if (!pInfo || !pInfo->bUsed)
        return;

    pInfo->bUsed = 0;
    if (g_nFMInfoCount)
        --g_nFMInfoCount;
}
