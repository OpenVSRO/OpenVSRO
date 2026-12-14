#include <windows.h>

#include "Launcher/TextStringManager.h"

#include <string.h>

#include "GFXFileManager/GFXFileManager.h"
#include "Launcher/TextParser.h"

CTextStringManager g_TextStringManager;

namespace
{
    // 0x4b4408 (static initialiser 0x490cb0): the text of unknown keys.
    LString g_strNoText("");

    // 0x447e40: pszSource without the surrounding quotes. A leading '"' is always dropped; the
    // last character only when it is the closing '"'.
    void StripQuotes(LString* pstrOut, const char* pszSource)
    {
        if (*pszSource != '"')
        {
            pstrOut->assign(pszSource, strlen(pszSource));
            return;
        }
        int nLast = (int)strlen(pszSource) - 1;
        if (nLast <= 0 || pszSource[nLast] != '"')
        {
            pstrOut->assign(pszSource + 1, strlen(pszSource + 1));
            return;
        }
        size_t nLength = nLast - 1;
        pstrOut->resize(nLength);
        memcpy((char*)pstrOut->c_str(), pszSource + 1, nLength);
    }

    // Columns between the key and the text of each language (g_nLanguage).
    int GetLanguageColumn(int nLanguage)
    {
        switch (nLanguage)
        {
        case 0:
            return 1;
        case 1:
            return 4;
        case 2:
            return 5;
        case 3:
            return 6;
        case 4:
            return 7;
        case 5:
            return 8;
        default:
            return 0;
        }
    }
}

CTextStringManager::CTextStringManager()
{
}

CTextStringManager::~CTextStringManager()
{
}

void CTextStringManager::Load(const char* pszPath, int nLanguage, IFileManager* pMedia)
{
    // A table that does not open or is shorter than its byte order mark is not loaded.
    HANDLE hPackFile = NULL;
    HANDLE hFile = NULL;
    DWORD dwSize;
    if (pMedia)
    {
        hPackFile = pMedia->Open(pszPath, GENERIC_READ, 0);
        if (hPackFile == INVALID_HANDLE_VALUE)
            return;
        dwSize = pMedia->GetFileSize(hPackFile, NULL);
    }
    else
    {
        hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE)
            return;
        dwSize = ::GetFileSize(hFile, NULL);
    }
    if (dwSize < 2 || dwSize == INVALID_FILE_SIZE)
    {
        if (pMedia)
            pMedia->Close(hPackFile);
        else
            CloseHandle(hFile);
        return;
    }

    // UTF-16 with byte order mark.
    WCHAR* pwszText = (WCHAR*)operator new(dwSize);
    DWORD dwRead;
    if (pMedia)
        pMedia->Read(hPackFile, pwszText, dwSize, &dwRead);
    else
        ReadFile(hFile, pwszText, dwSize, &dwRead, NULL);

    int nChars = (int)(dwSize >> 1) - 1;
    int nLength = WideCharToMultiByte(CP_ACP, 0, pwszText + 1, nChars, NULL, 0, NULL, NULL);
    char* pszText = (char*)operator new(nLength + 1);
    WideCharToMultiByte(CP_ACP, 0, pwszText + 1, nChars, pszText, nLength, NULL, NULL);
    pszText[nLength] = 0;
    operator delete(pwszText);

    // <service flag> TAB <key> TAB ... TAB <text of the language> ...
    CTextParser parser(pszText, nLength, false, FALSE);
    LString strToken;
    TEXT_SEPARATORS separators;
    separators.Add(0, 0);
    separators.Add('\t', 0);
    separators.Add('\r', 0);
    int nColumn = GetLanguageColumn(nLanguage);
    for (CTextLine* pLine = parser.NextLine(); pLine; pLine = parser.NextLine())
    {
        if (pLine->GetInt(NULL, true) != 1)
            continue;
        pLine->GetToken(&strToken, &separators, true, false);
        LString strKey(strToken, 0, LString::npos);

        // Past nColumn tabs (an empty column counts; a 0 byte stops the line there).
        for (int n = 0; n < nColumn; )
        {
            while (pLine->m_nPos < pLine->m_nLength)
            {
                char ch = pLine->m_pszText[pLine->m_nPos];
                if (ch == 0)
                    break;
                ++pLine->m_nPos;
                if (ch == '\t')
                    break;
            }
            if (pLine->m_nPos >= pLine->m_nLength)
                break;
            if (++n >= nColumn)
                break;
        }

        LString strText;
        if (pLine->m_nPos < pLine->m_nLength)
        {
            pLine->GetToken(&strToken, &separators, false, false);
            StripQuotes(&strText, strToken.c_str());
        }
        else
        {
            strText.assign("");
        }
        // The original looks the key up first and does not use the result.
        m_mapText.insert(TextMap::value_type(strKey, strText));
    }

    operator delete(pszText);
    if (pMedia)
        pMedia->Close(hPackFile);
    else
        CloseHandle(hFile);
}

const LString& CTextStringManager::GetText(const LString& strKey)
{
    if (strKey.size() == 0)
        return g_strNoText;
    TextMap::const_iterator it = m_mapText.find(strKey);
    if (it == m_mapText.end())
        return g_strNoText;
    return it->second;
}

const LString& CTextStringManager::GetText(const char* pszKey)
{
    if (!pszKey)
        return g_strNoText;
    LString strKey(pszKey);
    TextMap::const_iterator it = m_mapText.find(strKey);
    if (it == m_mapText.end())
        return g_strNoText;
    return it->second;
}

LString CTextStringManager::ConvertText(const char* pszText)
{
    LString strText(pszText);
    if (strText.find('\n') != LString::npos && *strText.c_str() == '"')
        strText.assign(strText.substr(1, strText.size() - 2), 0, LString::npos);
    return strText;
}
