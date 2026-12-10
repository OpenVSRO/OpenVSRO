// FMExePath.cpp: the host program's path and the last name that could not be opened (FMExePath.h).

#include <string.h>

#include "BSLib/BSDebug.h"
#include "FMExePath.h"

// 0x1003B658
char g_szExeName[FM_EXE_PATH_SIZE];
// 0x1003B760
char g_szExeDir[FM_EXE_PATH_SIZE];
// 0x1003B868
char g_szLastName[MAX_PATH];

// 0x1000BCC4
void InitExePath()
{
    char szFullPath[MAX_PATH];
    DWORD nLength = GetModuleFileNameA(NULL, szFullPath, sizeof(szFullPath));
    if (nLength == 0 || nLength >= sizeof(szFullPath))
    {
        g_szExeDir[0] = '\0';
        g_szExeName[0] = '\0';
        BSAssertFail();
        return;
    }

    char* pszName = szFullPath + nLength;
    while (pszName > szFullPath && pszName[-1] != '\\' && pszName[-1] != '/')
        --pszName;

    size_t nDirLength = (size_t)(pszName - szFullPath);
    size_t nNameLength = (size_t)(nLength - nDirLength);
    if (nNameLength == 0 || nDirLength >= sizeof(g_szExeDir)
        || nNameLength >= sizeof(g_szExeName))
    {
        g_szExeDir[0] = '\0';
        g_szExeName[0] = '\0';
        BSAssertFail();
        return;
    }

    memcpy(g_szExeDir, szFullPath, nDirLength);
    g_szExeDir[nDirLength] = '\0';
    memcpy(g_szExeName, pszName, nNameLength);
    g_szExeName[nNameLength] = '\0';
}
