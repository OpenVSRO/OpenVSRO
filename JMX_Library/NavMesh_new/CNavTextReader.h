#pragma once

// CNavTextReader.h: the BSLib text-reader calls of the navigation data loaders (RegionManagerBody /
// MapLoader). SR_GameServer links the server copy of BSLib/Util/StringCheck (default-constructed
// line reader, ReadInt() / ReadToken(std::string*, separators) / STRING_SEPARATORS::Add(ch)); the game
// client links the client copy (sro_client 0x4112E0 reader ctor with the two line options,
// 0x4013B0 ReadInt(pbValid, bSkipBlanks), 0x4018D0 ReadToken(LString*, separators, bSkipBlanks,
// bTerminate), 0x401070 STRING_SEPARATORS::Add). These wrappers call the matching form with the
// arguments that reproduce the server behaviour, so the loader bodies are the same in both builds.

#include <string>
#include <stdio.h>
#include "BSLib/Util/StringCheck.h"

inline BOOL NavDataFailure(const char* file, const char* stage)
{
    CreateDirectoryA("Report", NULL);
    FILE* report = NULL;
    if (fopen_s(&report, "Report\\NavData.txt", "a") == 0 && report)
    {
        fprintf(report, "PID=%lu file=%s stage=%s\n", GetCurrentProcessId(), file, stage);
        fclose(report);
    }
    return FALSE;
}

// The line reader of the loaders; both line options start FALSE (the loaders set them).
class CNavTextReader : public CStringLineReader
{
public:
#ifdef SRO_CLIENT
    CNavTextReader() : CStringLineReader(FALSE, FALSE) {}
#else
    CNavTextReader() {}
#endif
};

// Adds ch as a separator that ends a token without belonging to it.
inline bool NavSeparators_Add(STRING_SEPARATORS* pSeparators, char ch)
{
#ifdef SRO_CLIENT
    return pSeparators->Add(ch, 0);
#else
    return pSeparators->Add(ch);
#endif
}

// A decimal or 0x hexadecimal number after the blanks; 0 when none follows.
inline int NavLine_ReadInt(CStringProcess* pLine)
{
#ifdef SRO_CLIENT
    return pLine->ReadInt(NULL, true);
#else
    return pLine->ReadInt();
#endif
}

// Both loaders skip blanks before each token, including the previous tab separator.
// SR_GameServer passes 1 to 0x989D90 at all 17 navigation call sites (e.g. 0x98BFE1).
// The client passes (1, 0) to 0x4018D0.
inline BOOL NavLine_ReadToken(CStringProcess* pLine, std::string* pstrToken,
                              STRING_SEPARATORS* pSeparators)
{
#ifdef SRO_CLIENT
    LString strToken;
    BOOL bResult = pLine->ReadToken(&strToken, pSeparators, true, false);
    pstrToken->assign(strToken.c_str(), strToken.size());
    return bResult;
#else
    pLine->SkipBlanks();
    return pLine->ReadToken(pstrToken, pSeparators);
#endif
}

// An empty quoted field is valid in objext.ifo. A missing delimiter is not.
inline bool NavLine_ReadQuoted(CStringProcess* pLine, std::string* pToken,
                               STRING_SEPARATORS* pSeparators)
{
    (void)pSeparators;
    if (!pLine || !pToken) return false;
    while (pLine->m_nPos < pLine->m_nLen && pLine->m_pszLine[pLine->m_nPos] != '"')
        ++pLine->m_nPos;
    if (pLine->m_nPos >= pLine->m_nLen) return false;
    const int first = ++pLine->m_nPos;
    while (pLine->m_nPos < pLine->m_nLen && pLine->m_pszLine[pLine->m_nPos] != '"')
        ++pLine->m_nPos;
    if (pLine->m_nPos >= pLine->m_nLen) return false;
    pToken->assign(pLine->m_pszLine + first, pLine->m_nPos - first);
    ++pLine->m_nPos;
    return true;
}

inline int NavLine_ReadCount(CStringProcess* pLine)
{
    if (!pLine)
        return -1;
    pLine->SkipBlanks();
    int nCount = 0;
    int nStart = pLine->m_nPos;
    while (pLine->m_nPos < pLine->m_nLen)
    {
        char ch = pLine->m_pszLine[pLine->m_nPos];
        if (ch < '0' || ch > '9')
            break;
        int nDigit = ch - '0';
        if (nCount > (0x7FFFFFFF - nDigit) / 10)
            return -1;
        nCount = nCount * 10 + nDigit;
        ++pLine->m_nPos;
    }
    if (pLine->m_nPos == nStart)
        return -1;
    pLine->SkipBlanks();
    return pLine->GetData() == 0 ? nCount : -1;
}
