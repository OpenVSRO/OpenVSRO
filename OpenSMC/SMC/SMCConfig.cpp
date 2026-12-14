#include "SMCConfig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

namespace
{
    bool ReadNextToken(const char*& pCursor, char* pszOut, size_t nMaxOut)
    {
        while (*pCursor && (isspace((unsigned char)*pCursor) || *pCursor == ','))
            ++pCursor;

        if (*pCursor == '\0')
            return false;

        // Skip // line comments
        while (pCursor[0] == '/' && pCursor[1] == '/')
        {
            while (*pCursor && *pCursor != '\n')
                ++pCursor;
            while (*pCursor && isspace((unsigned char)*pCursor))
                ++pCursor;
            if (*pCursor == '\0')
                return false;
        }

        size_t i = 0;
        if (*pCursor == '"')
        {
            ++pCursor;
            while (*pCursor && *pCursor != '"' && i + 1 < nMaxOut)
                pszOut[i++] = *pCursor++;
            if (*pCursor == '"')
                ++pCursor;
        }
        else
        {
            while (*pCursor && !isspace((unsigned char)*pCursor) && *pCursor != ',' && i + 1 < nMaxOut)
                pszOut[i++] = *pCursor++;
        }
        pszOut[i] = '\0';
        return true;
    }
}

sSMCConfig::sSMCConfig()
    : wDivisionPort(0),
      bApplyAutoStartService(FALSE)
{
    memset(szDivisionIP, 0, sizeof(szDivisionIP));
}

bool sSMCConfig::LoadFromFile(const char* pszPath)
{
    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    DWORD dwSize = GetFileSize(hFile, NULL);
    if (dwSize == INVALID_FILE_SIZE)
    {
        CloseHandle(hFile);
        return false;
    }

    char* pBuf = (char*)malloc(dwSize + 1);
    if (!pBuf)
    {
        CloseHandle(hFile);
        return false;
    }

    DWORD dwRead = 0;
    ReadFile(hFile, pBuf, dwSize, &dwRead, NULL);
    CloseHandle(hFile);
    pBuf[dwRead] = '\0';

    const char* pCursor = pBuf;
    char szTok[1024] = { 0 };
    char szSection[1024] = { 0 };
    char szKey[1024] = { 0 };

    while (ReadNextToken(pCursor, szTok, sizeof(szTok)))
    {
        if (_stricmp(szTok, "SMC") == 0)
        {
            if (!ReadNextToken(pCursor, szTok, sizeof(szTok)) || _stricmp(szTok, "{") != 0)
                break;

            while (ReadNextToken(pCursor, szTok, sizeof(szTok)) && _stricmp(szTok, "}") != 0)
            {
                if (_stricmp(szTok, "DivisionManager") == 0)
                {
                    if (!ReadNextToken(pCursor, szTok, sizeof(szTok)))
                        break;
                    strcpy_s(szDivisionIP, sizeof(szDivisionIP), szTok);

                    // Read port
                    if (!ReadNextToken(pCursor, szTok, sizeof(szTok)))
                        break;
                    wDivisionPort = (WORD)atol(szTok);
                }
                else if (_stricmp(szTok, "ApplyAutoStartService") == 0)
                {
                    if (!ReadNextToken(pCursor, szTok, sizeof(szTok)))
                        break;
                    bApplyAutoStartService = (_stricmp(szTok, "1") == 0) ? TRUE : FALSE;
                    mapSections["SMC"]["ApplyAutoStartService"] = szTok;
                }
            }
            continue;
        }

        strcpy_s(szSection, sizeof(szSection), szTok);
        if (!ReadNextToken(pCursor, szTok, sizeof(szTok)) || _stricmp(szTok, "{") != 0)
            break;

        while (ReadNextToken(pCursor, szTok, sizeof(szTok)) && _stricmp(szTok, "}") != 0)
        {
            strcpy_s(szKey, sizeof(szKey), szTok);
            if (!ReadNextToken(pCursor, szTok, sizeof(szTok)))
                break;
            mapSections[szSection][szKey] = szTok;
        }
    }

    free(pBuf);
    return true;
}
