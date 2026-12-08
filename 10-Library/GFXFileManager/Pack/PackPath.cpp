#include "PackPath.h"

#include <stdlib.h>
#include <string.h>

// PackPath.cpp: path and find-pattern helpers of the pack manager.

// 0x1001268D
void ParseFindPattern(const char* pszPattern, SFindPattern* pOut)
{
    strcpy(pOut->szFull, pszPattern);
    pOut->bAnyName = 0;
    pOut->bAnyExt = 0;

    // The extension starts after the last '.' within the last 4 characters and after the last
    // '\'; -1 = none.
    const int nLen = (int)strlen(pszPattern);
    int nDot = nLen - 1;
    while (nDot >= 0)
    {
        const char c = pszPattern[nDot];
        if (c == '\\' || nDot <= nLen - 5)
        {
            nDot = -1;
            break;
        }
        if (c == '.')
            break;
        --nDot;
    }

    if (nDot >= 0)
    {
        memcpy(pOut->szName, pszPattern, nDot);
        pOut->szName[nDot] = 0;
        strcpy(pOut->szExt, pszPattern + nDot + 1);
    }
    else
    {
        strcpy(pOut->szName, pszPattern);
        pOut->szExt[0] = 0;
    }

    if (_stricmp(pOut->szName, "*") == 0 && strlen(pOut->szExt))
        pOut->bAnyName = 1;
    if (_stricmp(pOut->szExt, "*") == 0 && strlen(pOut->szName))
        pOut->bAnyExt = 1;
}

// 0x100127AD
int MatchFindPattern(const SFindPattern* pA, const SFindPattern* pB)
{
    if ((pA->bAnyName || pB->bAnyName || _stricmp(pA->szName, pB->szName) == 0)
        && (pA->bAnyExt || pB->bAnyExt || _stricmp(pA->szExt, pB->szExt) == 0))
    {
        return 0;
    }
    return _stricmp(pA->szFull, pB->szFull) != 0 ? -1 : 0;
}

// 0x10012821
bool SplitFullPath(const char* pszFull, char* pszDir, char* pszFile)
{
    char szDrive[4];
    char szDir[256];
    char szFileName[256];
    char szExt[256];
    _splitpath(pszFull, szDrive, szDir, szFileName, szExt);
    if (pszDir)
        _makepath(pszDir, szDrive, szDir, "", "");
    if (pszFile)
        _makepath(pszFile, "", "", szFileName, szExt);
    return true;
}

// 0x100128B5
bool NextPathToken(const char** ppszPath, char* pszToken)
{
    char cPrev = 0;
    for (;;)
    {
        const char c = **ppszPath;
        if (c == 0)
            break;
        ++*ppszPath;
        if (c == '\\')
        {
            // "X:\" keeps its backslash (the root token "Z:\").
            if (cPrev == ':')
                *pszToken++ = '\\';
            break;
        }
        *pszToken++ = c;
        cPrev = c;
    }
    *pszToken = 0;
    return true;
}

// 0x100128E5
bool AlwaysTrue()
{
    return true;
}
