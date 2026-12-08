#include <windows.h>

#include "LauncherConfig.h"

#include <stdlib.h>
#include <string.h>

#include "GFXFileManager/GFXFileManager.h"
#include "TextParser.h"

int g_nServiceType;
int g_nLanguage;
LString g_strServiceName("Silkroad");

namespace
{
    // The keys compare unsigned.
    typedef LMap<DWORD, REF_RECT>::Type RefRectMap;
    typedef LMap<DWORD, LString>::Type RefLinkUrlMap;

    // 0x4b8f94: launcher\refresources.txt
    RefRectMap g_mapRefRect;
    // 0x4b8fa0: launcher\reflinkurl.txt
    RefLinkUrlMap g_mapRefLinkUrl;

    // Reads pszPath of pMedia into a new 0-terminated buffer (NULL when it does not open).
    char* ReadMediaText(IFileManager* pMedia, const char* pszPath, int& nLength)
    {
        HANDLE hFile = pMedia->Open(pszPath, GENERIC_READ, 0);
        if (hFile == INVALID_HANDLE_VALUE)
            return NULL;
        DWORD dwSize = pMedia->GetFileSize(hFile, NULL);
        char* pszText = (char*)operator new(dwSize + 1);
        pszText[dwSize] = 0;
        DWORD dwRead;
        pMedia->Read(hFile, pszText, dwSize, &dwRead);
        pMedia->Close(hFile);
        nLength = (int)dwSize;
        return pszText;
    }
}

namespace
{
    struct NAME_VALUE
    {
        const char* pszName;
        int         nValue;
    };

    const NAME_VALUE LANGUAGES[] =
    {
        { "Korean",     0 },
        { "Chinese",    1 },
        { "Taiwan",     2 },
        { "Japan",      3 },
        { "English",    4 },
        { "Vietnam",    5 },
    };

    const NAME_VALUE COUNTRIES[] =
    {
        { "Korea",      SERVICE_KOREA },
        { "Chinese",    SERVICE_CHINESE },
        { "Taiwan",     SERVICE_TAIWAN },
        { "Japan",      SERVICE_JAPAN },
        { "Global",     SERVICE_GLOBAL },
        { "Vietnam",    SERVICE_VIETNAM },
    };

    const char* const SERVICE_NAMES[] =
    {
        "Silkroad",
        "Silkroad_TestIn",
        "Silkroad_TestExt",
    };

    // Every entry is compared (case-sensitive); the last match wins.
    void SetFromTable(const LString& strValue, const NAME_VALUE* pTable, size_t nCount, int& nOut)
    {
        for (size_t i = 0; i < nCount; ++i)
        {
            if (!strcmp(pTable[i].pszName, strValue.c_str()))
                nOut = pTable[i].nValue;
        }
    }
}

BOOL LoadServiceType(IFileManager* pMedia)
{
    int nLength;
    char* pszText = ReadMediaText(pMedia, "type.txt", nLength);
    if (!pszText)
        return FALSE;

    // Key = "Value"
    CTextParser parser(pszText, nLength);
    LString strToken;
    TEXT_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('"', 0);
    separators.Add(',', 0);
    separators.Add(' ', 0);
    for (CTextLine* pLine = parser.NextLine(); pLine; pLine = parser.NextLine())
    {
        pLine->GetToken(&strToken, &separators, true, false);
        if (!_stricmp("Language", strToken.c_str()))
        {
            pLine->SkipPast('"');
            pLine->GetToken(&strToken, &separators, true, false);
            SetFromTable(strToken, LANGUAGES, _countof(LANGUAGES), g_nLanguage);
        }
        if (!_stricmp("GameType", strToken.c_str()))
        {
            pLine->SkipPast('"');
            pLine->GetToken(&strToken, &separators, true, false);
            for (size_t i = 0; i < _countof(SERVICE_NAMES); ++i)
            {
                if (!strcmp(SERVICE_NAMES[i], strToken.c_str()))
                    g_strServiceName.assign(SERVICE_NAMES[i], strlen(SERVICE_NAMES[i]));
            }
        }
        if (!_stricmp("Country", strToken.c_str()))
        {
            pLine->SkipPast('"');
            pLine->GetToken(&strToken, &separators, true, false);
            SetFromTable(strToken, COUNTRIES, _countof(COUNTRIES), g_nServiceType);
        }
    }

    operator delete(pszText);
    return TRUE;
}

bool LoadRefResources(IFileManager* pMedia)
{
    int nLength;
    char* pszText = ReadMediaText(pMedia, "launcher\\refresources.txt", nLength);
    if (!pszText)
        return false;

    // { ID, X, Y, Width, Height }
    CTextParser parser(pszText, nLength);
    TEXT_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('"', 0);
    separators.Add(',', 0);
    separators.Add(' ', 0);
    LString strToken;
    for (CTextLine* pLine = parser.NextLine(); pLine; pLine = parser.NextLine())
    {
        pLine->GetToken(&strToken, &separators, true, false);
        if (_stricmp("{", strToken.c_str()))
            continue;
        pLine->GetToken(&strToken, &separators, true, false);
        DWORD dwID = atol(strToken.c_str());
        pLine->SkipPast(',');
        pLine->GetToken(&strToken, &separators, true, false);
        int nX = atol(strToken.c_str());
        pLine->SkipPast(',');
        pLine->GetToken(&strToken, &separators, true, false);
        int nY = atol(strToken.c_str());
        pLine->SkipPast(',');
        pLine->GetToken(&strToken, &separators, true, false);
        int nWidth = atol(strToken.c_str());
        pLine->SkipPast(',');
        pLine->GetToken(&strToken, &separators, true, false);
        int nHeight = atol(strToken.c_str());
        pLine->GetToken(&strToken, &separators, true, false);
        if (!_stricmp("}", strToken.c_str()))
        {
            REF_RECT& ref = g_mapRefRect[dwID];
            ref.nX = nX;
            ref.nY = nY;
            ref.nWidth = nWidth;
            ref.nHeight = nHeight;
        }
    }

    operator delete(pszText);
    return true;
}

bool LoadRefLinkUrl(IFileManager* pMedia)
{
    int nLength;
    char* pszText = ReadMediaText(pMedia, "launcher\\reflinkurl.txt", nLength);
    if (!pszText)
        return false;

    // { ID "URL" }
    CTextParser parser(pszText, nLength);
    LString strToken;
    TEXT_SEPARATORS separators;
    separators.Add('"', 0);
    separators.Add(',', 0);
    separators.Add(' ', 0);
    for (CTextLine* pLine = parser.NextLine(); pLine; pLine = parser.NextLine())
    {
        pLine->GetToken(&strToken, &separators, true, false);
        if (_stricmp("{", strToken.c_str()))
            continue;
        LString strUrl;
        pLine->GetToken(&strToken, &separators, true, false);
        DWORD dwID = atol(strToken.c_str());
        pLine->SkipPast('"');
        pLine->GetToken(&strToken, &separators, true, false);
        strUrl = strToken;
        pLine->SkipPast(' ');
        pLine->GetToken(&strToken, &separators, true, false);
        if (!_stricmp("}", strToken.c_str()))
            g_mapRefLinkUrl[dwID] = strUrl;
    }

    operator delete(pszText);
    return true;
}

REF_RECT GetRefRect(int nID)
{
    REF_RECT ref;
    RefRectMap::const_iterator it = g_mapRefRect.find((DWORD)nID);
    if (it == g_mapRefRect.end())
    {
        ref.nX = 0;
        ref.nY = 0;
        ref.nWidth = 0;
        ref.nHeight = 0;
    }
    else
    {
        ref = it->second;
    }
    return ref;
}

LString GetRefLinkUrl(int nIndex)
{
    RefLinkUrlMap::const_iterator it = g_mapRefLinkUrl.find((DWORD)nIndex);
    if (it == g_mapRefLinkUrl.end())
        return LString();
    return it->second;
}
