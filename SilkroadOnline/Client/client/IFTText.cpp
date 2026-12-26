#include "client/IFTText.h"

#include "GFXFileManager/FileManager.h"     // IFileManager::Read (slot 18)
#include "EngineCommon/EngineMath.h"        // Vector2
#include "client/SIFTVariable.h"            // Vector4
#include "client/CGame.h"                   // GetDefineValue
#include "BSLib/BSDebug.h"                  // BSAssertDialog (0x49E490)

#include <string.h>     // strncmp, strcmp

static const char s_szIFTTextSourceFile[] =
    "D:\\vss-od\\Silkroad\\tools & plugins\\InterfaceTool\\InterfaceToolLib\\IFTVariable.cpp";

// 0x110D62C
LVector<SIFTDefState>::Type g_sDefState;

// 0xED0A00
const char* g_aszIFTTypeName[7] =
{
    "INTEGER", "FLOAT", "POINT", "VECTOR", "RECT", "COLOR", "STRING",
};

// 0xB350D0
const char* SkipBlanks(const char* psz)
{
    while (*psz == '\t' || *psz == ' ')
        ++psz;
    return psz;
}

// 0xB350F0
int ClassifyDirective(const char* psz, const char** ppszArg)
{
    const char* pszText = SkipBlanks(psz);
    if (strncmp(pszText, "#ifdef", 6) == 0)
    {
        *ppszArg = pszText + 6;
        return EN_IFDEF;
    }
    if (strncmp(pszText, "#else", 5) == 0)
    {
        *ppszArg = pszText + 5;
        return EN_ELSE;
    }
    if (strncmp(pszText, "#endif", 6) == 0)
    {
        *ppszArg = pszText + 6;
        return EN_ENDIF;
    }
    return EN_NONE;
}

// 0xB35170: one byte per read. The line feed test runs before the end-of-file test, as in the original.
BOOL ReadRawLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine)
{
    char* pszOut = pszLine;
    DWORD dwRead;
    for (int nLength = 0; ; ++nLength)
    {
        if (pFileManager)
            pFileManager->Read(hFile, pszOut, 1, &dwRead);      // slot 18
        else
            ReadFile(hFile, pszOut, 1, &dwRead, NULL);
        if (*pszOut == '\n')
        {
            *pszOut = 0;
            if (nLength >= 1 && pszOut[-1] == '\r')
                pszOut[-1] = 0;
            return TRUE;
        }
        if (dwRead == 0)
        {
            if (nLength == 0)
                return FALSE;
            *pszOut = 0;
            return TRUE;
        }
        ++pszOut;
    }
}

// 0xB35230
int FindInterfaceTypeByName(const char* pszName)
{
    if (!pszName)
        return -1;
    for (int nType = 0; nType < 7; ++nType)
    {
        if (strcmp(g_aszIFTTypeName[nType], pszName) == 0)
            return nType;
    }
    return -1;
}

// 0xB35290
BOOL IsPointInRect(const Vector4* pRect, const Vector2* pPoint)
{
    return pRect->x <= pPoint->x && pRect->z + pRect->x > pPoint->x
        && pRect->y <= pPoint->y && pRect->w + pRect->y > pPoint->y;
}

// 0xB36600
void ReadWord(const char* psz, LString* pOut)
{
    pOut->erase();
    for (; *psz && *psz != '\t' && *psz != ' '; ++psz)
        pOut->append(1, *psz);
}

// 0xB36630: an unknown escape drops both characters.
void UnescapeString(LString* pStr)
{
    LString strResult;
    bool bEscape = false;
    for (const char* psz = pStr->c_str(); *psz; ++psz)
    {
        char ch = *psz;
        if (bEscape)
        {
            switch (ch)
            {
            case '"':           strResult.append(1, '"'); break;
            case 'N': case 'n': strResult.append(1, '\n'); break;
            case 'R': case 'r': strResult.append(1, '\r'); break;
            case 'T': case 't': strResult.append(1, '\t'); break;
            case '\\':          strResult.append(1, '\\'); break;
            default:            break;
            }
            bEscape = false;
        }
        else if (ch == '\\')
        {
            bEscape = true;
        }
        else
        {
            strResult.append(1, ch);
        }
    }
    pStr->assign(strResult, 0, LString::npos);
}

// 0xB36D60
void EscapeString(LString* pStr)
{
    if (pStr->empty())
        return;
    LString strResult;
    for (const char* psz = pStr->c_str(); *psz; ++psz)
    {
        switch (*psz)
        {
        case '\t': strResult.append("\\t", 2); break;
        case '\n': strResult.append("\\n", 2); break;
        case '\r': strResult.append("\\r", 2); break;
        case '"':  strResult.append("\\\"", 2); break;
        case '\\': strResult.append("\\\\", 2); break;
        default:   strResult.append(1, *psz); break;
        }
    }
    pStr->assign(strResult, 0, LString::npos);
}

// 0xB37610
BOOL AreAllDefinesActive()
{
    for (size_t i = 0; i < g_sDefState.size(); ++i)
    {
        if (!g_sDefState[i].bActive)
            return FALSE;
    }
    return TRUE;
}

// 0xB37A30: an #ifdef is active when config\define.txt defines its name (nonzero).
BOOL ReadPreprocessedLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine, int* pnDirective)
{
    *pnDirective = EN_NONE;
    if (!ReadRawLine(pFileManager, hFile, pszLine))
        return FALSE;

    const char* pszArg;
    *pnDirective = ClassifyDirective(pszLine, &pszArg);
    switch (*pnDirective)
    {
    case EN_NONE:
        if (!AreAllDefinesActive())
            *pszLine = 0;
        break;

    case EN_IFDEF:
    {
        LString strName;
        ReadWord(SkipBlanks(pszArg), &strName);
        SIFTDefState state;
        state.nDirective = *pnDirective;
        state.bActive = GetDefineValue(strName.c_str()) != 0;
        g_sDefState.push_back(state);
        *pszLine = 0;
        break;
    }

    case EN_ELSE:
    {
        if (g_sDefState.empty() && !BSAssertDialog(223, s_szIFTTextSourceFile, "g_sDefState.size()"))
            __debugbreak();
        SIFTDefState& s = g_sDefState[g_sDefState.size() - 1];
        if (s.nDirective != EN_IFDEF && !BSAssertDialog(225, s_szIFTTextSourceFile, "s.d == EN_IFDEF"))
            __debugbreak();
        s.nDirective = *pnDirective;
        s.bActive = !s.bActive;
        *pszLine = 0;
        break;
    }

    case EN_ENDIF:
        if (g_sDefState.empty() && !BSAssertDialog(233, s_szIFTTextSourceFile, "g_sDefState.size()"))
            __debugbreak();
        if (!g_sDefState.empty())
            g_sDefState.pop_back();
        *pszLine = 0;
        break;
    }
    return TRUE;
}

// 0xB37C40
BOOL ReadLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine)
{
    int nDirective;
    return ReadPreprocessedLine(pFileManager, hFile, pszLine, &nDirective);
}

BOOL WriteText(IFileManager* pFileManager, HANDLE hFile, const char* pszText)
{
    DWORD dwWritten;
    if (pFileManager)
        return pFileManager->Write(hFile, pszText, (DWORD)strlen(pszText), &dwWritten);     // slot 19
    return WriteFile(hFile, pszText, (DWORD)strlen(pszText), &dwWritten, NULL);
}
