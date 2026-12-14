#include "project/client_map_labels.h"
#include "CTextStringManager.h"

#include <stdlib.h>                                 // atol, free
#include <string.h>                                 // memcpy, strlen, _strlwr_s

#include "BSLib/BSDebug.h"                          // BSAssertDialog (0x49E490)
#include "BSLib/Util/StringCheck.h"                 // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "EngineCommon/MemPool.h"                   // CMemPool
#include "GFXFileManager/FileManager.h"             // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h"     // CStringLineReaderW
#include "gfx/gfxmainframe/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "MemBufManager.h"                          // CMemBufManager
#include "StringConvert.h"                          // WideToLString

static const char s_szTextStringManagerFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\TextStringManager.cpp";

// 0xEEDE38: the pool of the texts read (tag 'TEXT01', 500 per block; static initialiser 0xD75C40,
// atexit 0xD7CC20).
CMemPool<0x5445585430310000ui64, LWString, 500, 1> g_poolTextString;
// 0x00EEDE90
CTextStringManager g_TextStringManager;
// 0xEEDEF0: the storage of the define strings.
CMemBufManager g_TextDefineStringBuf;

// 0xEC3B70: the text of a missing key.
static const LWString s_strEmptyText;

// 0x8C5370 (cdecl): the column of the text tables that holds the language dwLanguage.
static int GetLanguageColumn(int nLanguage)
{
    switch ( nLanguage )
    {
    case 0:  return 2;
    case 1:  return 5;
    case 2:  return 6;
    case 3:  return 7;
    case 5:  return 9;
    case 6:  return 15;
    case 7:  return 12;
    case 8:  return 10;
    case 9:  return 11;
    case 10: return 13;
    case 11: return 14;
    }
    return 8;
}

// 0x8C6A90 (cdecl): the text of column nColumn of pLine into *pstrText (tab-separated columns from the
// start of the line). TRUE when it is neither empty nor "0". A terminator inside the skipped columns
// counts as a column without moving.
static BOOL ReadTextColumn(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, int nColumn,
                           LWString* pstrText)
{
    if ( nColumn == -1 )
        return FALSE;
    const int nLen = pLine->m_nLen;
    pLine->m_nPos = 0;
    if ( nColumn > 0 )
    {
        int nSkipped = 0;
        for ( ;; )
        {
            if ( pLine->m_nPos >= nLen )
            {
                pstrText->clear();
                return FALSE;
            }
            const wchar_t ch = pLine->m_pszLine[pLine->m_nPos];
            if ( ch )
            {
                ++pLine->m_nPos;
                if ( ch != L'\t' )
                    continue;
            }
            if ( pLine->m_nPos >= nLen )
            {
                pstrText->clear();
                return FALSE;
            }
            if ( ++nSkipped >= nColumn )
                break;
        }
    }
    pLine->ReadToken(pstrText, pSeparators, false, false);
    return !pstrText->empty() && pstrText->compare(0, pstrText->size(), L"0", 1) != 0;
}

// 0x8C6F50 (cdecl): pszSource into *pstrOut without its surrounding double quotes.
static void AssignUnquoted(LWString* pstrOut, const wchar_t* pszSource)
{
    if ( pszSource[0] != L'"' )
    {
        pstrOut->assign(pszSource, wcslen(pszSource));
        return;
    }
    const int nLast = (int)wcslen(pszSource) - 1;
    if ( nLast > 0 && pszSource[nLast] == L'"' )
    {
        const int nInner = nLast - 1;
        pstrOut->assign(pszSource + 1, nInner);
        return;
    }
    pstrOut->assign(pszSource + 1, wcslen(pszSource + 1));
}

// 0x8CA6A0
CTextStringManager::CTextStringManager()
    : m_pSeekIFileMgr(NULL)
    , m_pReadBuffer(NULL)
    , m_nReadBufferChars(0)
{
}

// 0x8CA720. The define strings stay in g_TextDefineStringBuf.
CTextStringManager::~CTextStringManager()
{
    m_pSeekIFileMgr = NULL;
    if ( m_pReadBuffer )
    {
        free(m_pReadBuffer);            // operator new -> free in this CRT
        m_pReadBuffer = NULL;
    }
    m_nReadBufferChars = 0;
    for ( TextEntryMap::iterator it = m_mapTextEntry.begin(); it != m_mapTextEntry.end(); ++it )
    {
        if ( it->second.pText )
        {
            g_poolTextString.Delete(it->second.pText);      // 0x8C6860
            it->second.pText = NULL;
        }
    }
}

// 0x8C7020
BOOL CTextStringManager::ReadTextEntry(STextStringEntry* pEntry)
{
    if ( pEntry->pText )
        return TRUE;

    pEntry->pText = g_poolTextString.New();
    pEntry->pText->clear();
    if ( pEntry->dwSize )
    {
        const DWORD nChars = (pEntry->dwSize >> 1) + 1;
        if ( m_nReadBufferChars < nChars )
        {
            if ( m_pReadBuffer )
            {
                free(m_pReadBuffer);
                m_pReadBuffer = NULL;
            }
            m_pReadBuffer = static_cast<wchar_t*>(operator new(2 * nChars));
            m_nReadBufferChars = nChars;
        }
        m_pReadBuffer[pEntry->dwSize >> 1] = 0;
        m_pSeekIFileMgr->Seek(pEntry->hFile, pEntry->dwOffset, FILE_BEGIN);
        DWORD dwRead;
        m_pSeekIFileMgr->Read(pEntry->hFile, m_pReadBuffer, pEntry->dwSize, &dwRead);
        AssignUnquoted(pEntry->pText, m_pReadBuffer);
    }
    return TRUE;
}

// 0x8C9B20
const LWString* CTextStringManager::GetTextEntry(const LString& strKey)
{
    if ( strKey.empty() )
        return &s_strEmptyText;
    TextEntryMap::iterator it = m_mapTextEntry.find(strKey);
    if ( it == m_mapTextEntry.end() )
    {
        const LWString* fallback = FindMissingMapLabel(strKey);
        return fallback ? fallback : &s_strEmptyText;
    }
    STextStringEntry& entry = it->second;
    if ( entry.pText || ReadTextEntry(&entry) )
    {
        if (entry.pText->empty())
        {
            const LWString* fallback = FindMissingMapLabel(strKey);
            if (fallback) return fallback;
        }
        return entry.pText;
    }
    return &s_strEmptyText;
}

// 0x8C9C30
const LWString* CTextStringManager::GetText(const wchar_t* pszKey)
{
    LString strKey = WideToLString(pszKey);
    return GetTextEntry(strKey);
}

// 0x8C9BB0
const LWString* CTextStringManager::GetText(const LWString& strKey)
{
    LString strNarrowKey = WideToLString(strKey);
    return GetTextEntry(strNarrowKey);
}

// 0x8CA8F0. The file buffer is never freed (quirk).
char CTextStringManager::LoadDefineStrings(const char* pszPath, IFileManager* pFM)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return 0;
    const DWORD dwSize = pFM->GetFileSize(hFile, NULL);
    char* pszText = static_cast<char*>(operator new(dwSize + 1));
    pszText[dwSize] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pszText, dwSize, &dwRead);
    pFM->Close(hFile);

    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, dwSize);
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    separators.Add(',', 0);
    LString strToken;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        const DWORD dwID = (DWORD)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        char* pszString = g_TextDefineStringBuf.AllocString((int)strToken.size());   // 0x56EC20
        memcpy(pszString, strToken.c_str(), strToken.size());
        if ( m_DefineStrings.find(dwID) != m_DefineStrings.end()
            && !BSAssertDialog(116, s_szTextStringManagerFile,
                               "m_DefineStrings.find(dwID) == m_DefineStrings.end()") )
            __debugbreak();
        m_DefineStrings.insert(DefineStringMap::value_type(dwID, pszString));
    }
    return 0;
}

// 0x8CAC30
char CTextStringManager::LoadTextStrings(const char* pszPath, DWORD dwLanguage, IFileManager* pFM,
                                         int nPreferredLanguage, int bFileList)
{
    if ( !pFM && !BSAssertDialog(245, s_szTextStringManagerFile, "FileMgr is Null!") )
        __debugbreak();

    LWString strText;
    STRING_SEPARATORS_W separators;
    int nPreferredColumn = -1;

    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
    const DWORD dwSize = pFM->GetFileSize(hFile, NULL);
    wchar_t* pszFile = static_cast<wchar_t*>(operator new(2 * (dwSize + 1)));
    DWORD dwRead;
    pFM->Read(hFile, pszFile, dwSize, &dwRead);

    // The text after the UTF-16 byte-order mark.
    CStringLineReaderW reader(FALSE, TRUE);
    reader.Attach(pszFile + 1, (dwSize >> 1) - 1);
    separators.Add(L'\0', 0);
    separators.Add(L'\t', 0);
    separators.Add(L'\r', 0);

    if ( nPreferredLanguage != -1 )
        nPreferredColumn = GetLanguageColumn(nPreferredLanguage);
    const int nColumn = GetLanguageColumn((int)dwLanguage);

    if ( !m_pSeekIFileMgr )
        m_pSeekIFileMgr = pFM;
    if ( m_pSeekIFileMgr != pFM && !BSAssertDialog(279, s_szTextStringManagerFile, "m_pSeekIFileMgr == pIFileMgr") )
        __debugbreak();

    // A list file names its tables relative to its own folder.
    LString strFolder;
    if ( bFileList )
    {
        strFolder.assign(pszPath, strlen(pszPath));
        const int nSlash = (int)strFolder.rfind("\\");
        if ( nSlash >= 0 )
            strFolder.resize(nSlash + 1);
        else
            strFolder.clear();
    }

    for ( CStringProcessW* pLine = reader.NextNonEmptyLine(); pLine; pLine = reader.NextNonEmptyLine() )
    {
        if ( bFileList )
        {
            LString strName = WideToLString(pLine->m_pszLine);
            _strlwr_s(&strName[0], strName.size() + 1);
            LString strTablePath = strFolder;
            strTablePath.append(strName);
            LoadTextStrings(strTablePath.c_str(), dwLanguage, pFM, nPreferredLanguage, 0);
            continue;
        }

        if ( pLine->ReadInt(NULL, true) != 1 )
            continue;

        // The byte position of the reader after this line (relative to the text start); one more
        // character pair when the line did not end on a terminator.
        int nLineEndBytes = 2 * (int)(reader.m_pszCursor - reader.m_pszText);
        if ( reader.m_pszText[nLineEndBytes / 2 - 1] )
            nLineEndBytes += 4;

        LWString strKey;
        pLine->ReadToken(&strKey, &separators, true, false);
        if ( !ReadTextColumn(pLine, &separators, nPreferredColumn, &strText) )
            ReadTextColumn(pLine, &separators, nColumn, &strText);

        const int nTextBytes = 2 * (int)strText.size();
        const int nRestChars = pLine->m_nPos - (int)wcslen(pLine->m_pszLine);
        STextStringEntry entry;
        entry.hFile = hFile;
        entry.dwOffset = (DWORD)(2 * nRestChars - nTextBytes + nLineEndBytes - 2);
        entry.dwSize = (DWORD)nTextBytes;
        entry.pText = NULL;
        m_mapTextEntry.insert(TextEntryMap::value_type(WideToLString(strKey), entry));   // 0x8CA120
    }

    free(pszFile);                      // operator new -> free in this CRT
    return 0;
}
