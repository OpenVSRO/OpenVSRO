// FMExePath.cpp: the host program's path and the last name that could not be opened (FMExePath.h).

#include <stdlib.h>
#include <string.h>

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
    char szDrive[4];
    char szDir[256];
    char szFileName[256];
    char szExt[256];

    // The command line without its leading quote; the arguments stay in the text.
    // BUG(GFX-001): the whole command line goes into the MAX_PATH buffer: a command line of
    // 260+ characters overruns it (the original then dies on its /GS check, 0xC0000409).
    const char* pszCommandLine = GetCommandLineA();
    if (*pszCommandLine == '"')
        strcpy(szFullPath, pszCommandLine + 1);
    else
        strcpy(szFullPath, pszCommandLine);

    _splitpath(szFullPath, szDrive, szDir, szFileName, szExt);

    // A quoted path without arguments leaves the closing quote at the end of the extension.
    size_t nExtLen = strlen(szExt);
    if (nExtLen != 0 && szExt[nExtLen - 1] == '"')
        szExt[nExtLen - 1] = '\0';

    _makepath(g_szExeDir, szDrive, szDir, "", "");
    _makepath(g_szExeName, "", "", szFileName, szExt);
}
