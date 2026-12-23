#include "BSLib/Util/StringCheck.h"

#include <ctype.h>
#include <string.h>

#ifdef SRO_CLIENT
#include "GFXFileManager/FileManager.h"           // IFileManager (LoadFromFile)
#include "gfx/gfxmainframe/StringLineReaderW.h"   // CStringLineReaderW, CStringProcessW
#endif

// ---------------------------------------------------------------------------------------------
// Separators and CStringProcess

#ifndef SRO_CLIENT
// 0x6e1760
bool STRING_SEPARATORS::Add(char ch)
{
    int nUsed = nCount;
    if (nUsed >= 100)
        return false;
    for (int i = 0; i < nUsed; ++i)
    {
        if (szChar[i] == ch)
        {
            chLast = ch;
            return false;
        }
    }
    szChar[nUsed] = ch;
    byInclude[nCount] = 0;
    ++nCount;
    return true;
}
#endif

bool CStringProcess::IsBlank(char ch)
{
    return ch == ' ' || (ch > 0 && ch <= 0x10);
}

BOOL CStringProcess::IsDigit(char ch, bool bHex)
{
    if (isdigit(ch))
        return TRUE;
    if (bHex)
    {
        if (ch >= 'a' && ch <= 'f')
            return TRUE;
        if ((BYTE)(ch - 'A') <= 5)
            return TRUE;
    }
    return FALSE;
}

bool CStringProcess::SkipBlanks()
{
    bool bMoved = false;
    while (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos];
        if (!ch || !IsBlank(ch))
            break;
        ++m_nPos;
        bMoved = true;
    }
    return bMoved;
}

#ifndef SRO_CLIENT
bool CStringProcess::IsNumberAhead()
{
    int nSaved = m_nPos;
    bool bNumber = false;
    SkipBlanks();
    int nDigit;
    if (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos++];
        if (ch == '-' || ch == '+')
        {
            char chNext = 0;
            if (m_nPos < m_nLen)
                chNext = m_pszLine[m_nPos++];
            nDigit = isdigit(chNext);
        }
        else
        {
            nDigit = isdigit((BYTE)ch);
        }
    }
    else
    {
        nDigit = isdigit(0);
    }
    if (nDigit)
        bNumber = true;
    m_nPos = nSaved > m_nLen ? 0 : nSaved;
    return bNumber;
}

int CStringProcess::ReadInt()
{
    m_bPositive = true;
    if (!IsNumberAhead())
        return 0;
    int nFirst = 0;
    bool bHex = false;
    int nChars = 0;
    int nValue = 0;
    SkipBlanks();
    const char* pszNumber = m_pszLine + m_nPos;
    while (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos];
        if (!ch)
            break;
        if ((ch == 'x' || ch == 'X') && nChars == 1)
        {
            nFirst = nChars + 1;
            bHex = true;
        }
        else if (!IsDigit(ch, bHex))
        {
            if (nChars != 0)
                break;
            if (ch == '-')
                m_bPositive = false;
            else if (ch != '+')
                break;
            nFirst = 1;
        }
        if (m_nPos < m_nLen)
            ++m_nPos;
        ++nChars;
    }
    int nFactor = 1;
    if (bHex)
    {
        for (int i = nChars - 1; i >= nFirst; --i)
        {
            char ch = pszNumber[i];
            char chValue;
            if ((BYTE)(ch - 'a') <= 5)
                chValue = (char)(ch - 'a' + 10);
            else if ((BYTE)(ch - 'A') <= 5)
                chValue = (char)(ch - 'A' + 10);
            else
                chValue = (char)(ch - '0');
            nValue += chValue * nFactor;
            nFactor *= 16;
        }
    }
    else
    {
        for (int i = nChars - 1; i >= nFirst; --i)
        {
            nValue += (pszNumber[i] - '0') * nFactor;
            nFactor *= 10;
        }
    }
    if (!m_bPositive)
        nValue = -nValue;
    return nValue;
}

BOOL CStringProcess::ReadToken(std::string* pstrToken, STRING_SEPARATORS* pSeparators)
{
    if (pstrToken)
        pstrToken->erase();
    for (;;)
    {
        char ch = m_nPos < m_nLen ? m_pszLine[m_nPos] : 0;
        for (int i = 0; i < pSeparators->nCount; ++i)
        {
            if (pSeparators->szChar[i] == ch)
            {
                pSeparators->chLast = ch;
                if (!pSeparators->byInclude[i])
                    return TRUE;
                break;
            }
        }
        if (!ch)
            return TRUE;
        if (pstrToken)
            pstrToken->append(1, ch);
        if (m_nPos < m_nLen)
            ++m_nPos;
        for (int i = 0; i < pSeparators->nCount; ++i)
        {
            if (pSeparators->szChar[i] == ch)
            {
                pSeparators->chLast = ch;
                return TRUE;
            }
        }
    }
}

void CStringProcess::SkipColumns(int nCount)
{
    if (nCount <= 0)
        return;
    int nSkipped = 0;
    for (;;)
    {
        while (m_nPos < m_nLen)
        {
            char ch = m_pszLine[m_nPos];
            if (!ch)
                break;
            ++m_nPos;
            if (ch == '\t')
                break;
        }
        if (m_nPos >= m_nLen)
            return;
        if (++nSkipped >= nCount)
            return;
    }
}

#else   // SRO_CLIENT: the client's members (sro_client 0x401230..0x401AE0)

// Client 0x4012F0. isdigit gets the (signed) char after a sign, the unsigned byte otherwise.
bool CStringProcess::IsNumberAhead(bool bSkipBlanks)
{
    int nSaved = m_nPos;
    bool bNumber = false;
    if (bSkipBlanks)
        SkipBlanks();
    int nDigit;
    if (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos++];
        if (ch == '-' || ch == '+')
        {
            char chNext = 0;
            if (m_nPos < m_nLen)
                chNext = m_pszLine[m_nPos++];
            nDigit = isdigit(chNext);
        }
        else
        {
            nDigit = isdigit((BYTE)ch);
        }
    }
    else
    {
        nDigit = isdigit(0);
    }
    if (nDigit)
        bNumber = true;
    m_nPos = nSaved > m_nLen ? 0 : nSaved;
    return bNumber;
}

// Client 0x4013B0
int CStringProcess::ReadInt(bool* pbValid, bool bSkipBlanks)
{
    m_bPositive = true;
    bool bNumber = IsNumberAhead(bSkipBlanks);
    int nFirst = 0;
    if (pbValid)
        *pbValid = bNumber;
    if (!bNumber)
        return 0;
    bool bHex = false;
    int nChars = 0;
    int nValue = 0;
    if (bSkipBlanks)
        SkipBlanks();
    const char* pszNumber = m_pszLine + m_nPos;
    while (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos];
        if (!ch)
            break;
        if ((ch == 'x' || ch == 'X') && nChars == 1)
        {
            nFirst = 2;
            bHex = true;
        }
        else if (!IsDigit(ch, bHex))
        {
            if (nChars)
                break;
            if (ch == '-')
                m_bPositive = false;
            else if (ch != '+')
                break;
            nFirst = 1;
        }
        if (m_nPos < m_nLen)
            ++m_nPos;
        ++nChars;
    }
    int nFactor = 1;
    if (bHex)
    {
        for (int i = nChars - 1; i >= nFirst; --i)
        {
            char ch = pszNumber[i];
            char chValue;
            if ((BYTE)(ch - 'a') <= 5)
                chValue = (char)(ch - ('a' - 10));
            else if ((BYTE)(ch - 'A') <= 5)
                chValue = (char)(ch - ('A' - 10));
            else
                chValue = (char)(ch - '0');
            nValue += nFactor * chValue;
            nFactor *= 16;
        }
    }
    else
    {
        for (int i = nChars - 1; i >= nFirst; --i)
        {
            nValue += nFactor * (pszNumber[i] - '0');
            nFactor *= 10;
        }
    }
    if (!m_bPositive)
        return -nValue;
    return nValue;
}

// Client 0x401510
__int64 CStringProcess::ReadInt64(bool* pbValid, bool bSkipBlanks)
{
    m_bPositive = true;
    bool bNumber = IsNumberAhead(bSkipBlanks);
    int nChars = 0;
    if (pbValid)
        *pbValid = bNumber;
    if (!bNumber)
        return 0;
    bool bSign = false;
    __int64 nValue = 0;
    if (bSkipBlanks)
        SkipBlanks();
    const char* pszNumber = m_pszLine + m_nPos;
    while (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos];
        if (!ch)
            break;
        if (!isdigit(ch))
        {
            if (nChars)
                break;
            if (ch == '-')
                m_bPositive = false;
            else if (ch != '+')
                break;
            bSign = true;
        }
        if (m_nPos < m_nLen)
            ++m_nPos;
        ++nChars;
    }
    int nFirst = bSign == true ? 1 : 0;
    __int64 nFactor = 1;
    for (int i = nChars - 1; i >= nFirst; --i)
    {
        nValue += (__int64)(pszNumber[i] - '0') * nFactor;
        nFactor *= 10;
    }
    if (!m_bPositive)
        return -nValue;
    return nValue;
}

// Client 0x401650 (bSkipBlanks folded to true by LTCG: ReadFloat is its only caller)
bool CStringProcess::IsRealAhead(bool bSkipBlanks)
{
    int nSaved = m_nPos;
    bool bNumber = false;
    if (bSkipBlanks)
        SkipBlanks();
    int nDigit;
    if (m_nPos < m_nLen)
    {
        char ch = m_pszLine[m_nPos++];
        if (ch == '-' || ch == '+')
        {
            char chNext = 0;
            if (m_nPos < m_nLen)
                chNext = m_pszLine[m_nPos++];
            nDigit = isdigit(chNext);
        }
        else
        {
            nDigit = isdigit(ch);
        }
    }
    else
    {
        nDigit = isdigit(0);
    }
    if (nDigit)
        bNumber = true;
    m_nPos = nSaved > m_nLen ? 0 : nSaved;
    return bNumber;
}

// Inlined into ReadFloat 0x4016D0 (no own body). As CStringProcessW::ReadDouble: the
// exponent is accepted after the integer part too and in either case, and its validity
// goes to a local flag; a failed read clears *pbValid.
double CStringProcess::ReadDouble(bool* pbValid, bool bSkipBlanks)
{
    bool bNumber = IsRealAhead(bSkipBlanks);
    if (!bNumber)
    {
        if (pbValid)
            *pbValid = false;
        return -1.0;
    }
    if (pbValid)
        *pbValid = bNumber;
    if (bSkipBlanks)
        SkipBlanks();
    bool bIntValid;
    int nInt = ReadInt(&bIntValid, bSkipBlanks);
    bool bPositive = m_bPositive;
    if (!bPositive)
        nInt = -nInt;
    double dValue = (double)nInt;
    if (m_nPos < m_nLen && m_pszLine[m_nPos] == '.')
    {
        m_nPos = m_nPos + 1;
        double dFraction = 0.1;
        char ch;
        for (;;)
        {
            ch = m_nPos < m_nLen ? m_pszLine[m_nPos] : 0;
            if (!isdigit(ch))
                break;
            if (m_nPos < m_nLen)
                ++m_nPos;
            int nDigit = ch - '0';
            dValue = (double)nDigit * dFraction + dValue;
            dFraction = dFraction / 10.0;
        }
    }
    // Not in the original (fix): see CStringProcessW::ReadDouble.
    if (m_nPos < m_nLen && (m_pszLine[m_nPos] == 'E' || m_pszLine[m_nPos] == 'e'))
    {
        ++m_nPos;
        bool bExpValid = false;
        int nExp = ReadInt(&bExpValid, false);
        double dScale;
        if (nExp < 0)
        {
            dScale = 0.1;
            nExp = -nExp;
        }
        else
        {
            dScale = 10.0;
        }
        if (nExp > 0)
        {
            double dResult = dValue;
            do
            {
                dResult = dResult * dScale;
            } while (--nExp);
            dValue = dResult;
        }
    }
    if (!bPositive)
        return -dValue;
    return dValue;
}

// Client 0x4016D0 (bSkipBlanks folded to true by LTCG)
float CStringProcess::ReadFloat(bool* pbValid, bool bSkipBlanks)
{
    return (float)ReadDouble(pbValid, bSkipBlanks);
}

// Client 0x401820. The high nibble of a byte is stored before its second digit is checked.
float CStringProcess::ReadFloatHex(bool* pbValid)
{
    SkipBlanks();
    int nLen = m_nLen;
    float fValue = 0.0f;
    BYTE* pbyOut = (BYTE*)&fValue;
    int nBytes = 0;
    while (m_nPos < nLen)
    {
        const char* psz = m_pszLine;
        BYTE byHigh = (BYTE)psz[m_nPos];
        int nPos = m_nPos + 1;
        m_nPos = nPos;
        if (byHigh >= '0' && byHigh <= '9')
            byHigh = (BYTE)(byHigh - '0');
        else if (byHigh >= 'A' && byHigh <= 'F')
            byHigh = (BYTE)(byHigh - ('A' - 10));
        else
            break;
        *pbyOut = (BYTE)(byHigh << 4);
        if (nPos >= nLen)
            break;
        BYTE byLow = (BYTE)psz[nPos];
        m_nPos = nPos + 1;
        if (byLow >= '0' && byLow <= '9')
            byLow = (BYTE)(byLow - '0');
        else if (byLow >= 'A' && byLow <= 'F')
            byLow = (BYTE)(byLow - ('A' - 10));
        else
            break;
        *pbyOut |= byLow;
        ++pbyOut;
        if (++nBytes >= 4)
        {
            if (pbValid)
                *pbValid = true;
            return fValue;
        }
    }
    if (pbValid)
        *pbValid = false;
    return fValue;
}

// Client 0x401AE0
float CStringProcess::ReadFloatOrMinusOne(CStringProcess* pLine)
{
    bool bValid;
    float fValue = pLine->ReadFloat(&bValid, true);
    if (!bValid)
        return -1.0f;
    return fValue;
}

// Client 0x4018D0
BOOL CStringProcess::ReadToken(LString* pstrToken, STRING_SEPARATORS* pSeparators,
                               bool bSkipBlanks, bool bTerminate)
{
    if (pstrToken)
        pstrToken->erase();
    if (bSkipBlanks)
        SkipBlanks();
    for (;;)
    {
        char ch = m_nPos < m_nLen ? m_pszLine[m_nPos] : 0;
        int i = 0;
        if (pSeparators->nCount > 0)
        {
            while (pSeparators->szChar[i] != ch)
            {
                if (++i >= pSeparators->nCount)
                    break;
            }
            if (i < pSeparators->nCount)
            {
                pSeparators->chLast = ch;
                if (!pSeparators->byInclude[i])
                    break;
            }
        }
        if (!ch)
            break;
        if (pstrToken)
            pstrToken->append(1, ch);
        if (m_nPos < m_nLen)
            ++m_nPos;
        if (pSeparators->nCount > 0)
        {
            int j = 0;
            while (pSeparators->szChar[j] != ch)
            {
                if (++j >= pSeparators->nCount)
                    break;
            }
            if (j < pSeparators->nCount)
            {
                pSeparators->chLast = ch;
                break;
            }
        }
    }
    if (bTerminate)
    {
        if (m_nPos < m_nLen)
            m_pszLine[m_nPos] = 0;
        m_nPos = m_nPos + 1 > m_nLen ? 0 : m_nPos + 1;
    }
    return TRUE;
}

// Client 0x4019B0
BOOL CStringProcess::ReadTokenEquals(const char* psz)
{
    STRING_SEPARATORS separators;
    separators.Add(' ', 0);
    separators.Add(0, 0);
    LString strToken;
    ReadToken(&strToken, &separators, true, false);
    return _stricmp(strToken.c_str(), psz) == 0;
}

#endif  // SRO_CLIENT

// ---------------------------------------------------------------------------------------------
// CStringLineReader

#ifdef SRO_CLIENT
// Client 0x4112E0
CStringLineReader::CStringLineReader(BOOL bSingleBreaks, BOOL bSkipBlanks)
{
    m_bSingleBreaks = bSingleBreaks;
    m_bSkipBlanks = bSkipBlanks;
#else
CStringLineReader::CStringLineReader()
{
    m_bSingleBreaks = FALSE;
    m_bSkipBlanks = FALSE;
#endif
    m_pszText = NULL;
    m_pszCursor = NULL;
    m_nSize = 0;
    m_bEnd = true;
    m_nRemain = 0;
    m_bInComment = false;
    m_nLine = 0;
    m_bCommentAtStart = false;
}

void CStringLineReader::Attach(char* pszText, int nSize)
{
    m_bEnd = pszText == NULL;
    m_pszText = pszText;
    m_pszCursor = pszText;
    m_nSize = nSize;
    m_nRemain = nSize;
    m_bInComment = false;
    m_nLine = 0;
    m_bCommentAtStart = false;
}

char* CStringLineReader::NextLineEnd(char* psz)
{
    if (m_nRemain <= 0)
    {
        m_bEnd = true;
        return psz;
    }
    for (;;)
    {
        --m_nRemain;
        char ch = *psz;
        if (!ch)
            return psz + 1;
        if (m_bSingleBreaks)
        {
            if (ch == '\r')
            {
                if (psz[1] != '\n')
                {
                    *psz = 0;
                    return psz + 1;
                }
                *psz = '\t';
            }
            else if (ch == '\n')
            {
                if (psz[1] != '\r')
                {
                    *psz = 0;
                    return psz + 1;
                }
                *psz = '\t';
            }
        }
        else if (ch == '\r' && psz[1] == '\n')
        {
            psz[0] = 0;
            psz[1] = 0;
            --m_nRemain;
            return psz + 2;
        }
        ++psz;
        if (m_nRemain <= 0)
        {
            *psz = 0;
            return psz;
        }
    }
}

CStringProcess* CStringLineReader::ReadLine()
{
    bool bDone = m_bInComment != true;
    char* pszLine = m_pszCursor;
    m_pszCursor = NextLineEnd(pszLine);
    if (m_bEnd != true)
    {
        for (;;)
        {
            ++m_nLine;
            m_Line.m_pszLine = pszLine;
            m_Line.m_nLen = pszLine ? (int)strlen(pszLine) : 0;
            m_Line.m_nPos = 0;
            if (!m_bInComment)
            {
                // Only the first '/' of the line is looked at.
                while (m_Line.m_nPos < m_Line.m_nLen && m_Line.m_pszLine[m_Line.m_nPos])
                {
                    if (m_Line.m_pszLine[m_Line.m_nPos] != '/')
                    {
                        ++m_Line.m_nPos;
                        continue;
                    }
                    int nSlash = m_Line.m_nPos;
                    BOOL bAtStart = TRUE;
                    if (m_bCommentAtStart)
                    {
                        m_Line.m_nPos = 0;
                        m_Line.SkipBlanks();
                        if (nSlash != m_Line.m_nPos)
                            bAtStart = FALSE;
                        m_Line.m_nPos = nSlash > m_Line.m_nLen ? 0 : nSlash;
                    }
                    if (m_Line.m_nPos < m_Line.m_nLen)
                        ++m_Line.m_nPos;
                    if (m_Line.m_nPos < m_Line.m_nLen)
                    {
                        char ch = m_Line.m_pszLine[m_Line.m_nPos++];
                        if (ch == '*')
                        {
                            m_Line.m_nPos = nSlash > m_Line.m_nLen ? 0 : nSlash;
                            if (m_Line.m_nPos < m_Line.m_nLen)
                                m_Line.m_pszLine[m_Line.m_nPos] = 0;
                            m_bInComment = true;
                        }
                        else if (ch == '/' && bAtStart)
                        {
                            m_Line.m_nPos = nSlash > m_Line.m_nLen ? 0 : nSlash;
                            if (m_Line.m_nPos < m_Line.m_nLen)
                                m_Line.m_pszLine[m_Line.m_nPos] = 0;
                        }
                    }
                    break;
                }
            }
            else
            {
                while (m_Line.m_nPos < m_Line.m_nLen && m_Line.m_pszLine[m_Line.m_nPos])
                {
                    if (m_Line.m_pszLine[m_Line.m_nPos] != '*')
                    {
                        ++m_Line.m_nPos;
                        continue;
                    }
                    if (m_Line.m_nPos < m_Line.m_nLen)
                        ++m_Line.m_nPos;
                    if (m_Line.m_nPos < m_Line.m_nLen)
                    {
                        char ch = m_Line.m_pszLine[m_Line.m_nPos++];
                        if (ch == '/')
                        {
                            m_bInComment = false;
                            bDone = true;
                            pszLine = m_Line.m_pszLine + m_Line.m_nPos;
                        }
                    }
                    break;
                }
            }
            m_Line.m_pszLine = pszLine;
            m_Line.m_nLen = pszLine ? (int)strlen(pszLine) : 0;
            m_Line.m_nPos = 0;
            if (bDone)
                break;
            pszLine = m_pszCursor;
            m_pszCursor = NextLineEnd(pszLine);
            if (m_bEnd == true)
                break;
        }
    }
    if (m_bEnd)
        return NULL;
    return &m_Line;
}

CStringProcess* CStringLineReader::NextNonEmptyLine()
{
    CStringProcess* pLine = ReadLine();
    while (pLine)
    {
        if (m_bSkipBlanks)
            pLine->SkipBlanks();
        if (pLine->m_nPos < pLine->m_nLen && pLine->m_pszLine[pLine->m_nPos])
            return pLine;
        pLine = ReadLine();
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// CStringCheck

#ifndef SRO_CLIENT
void String_ToLowerMbcs(const char* psz, std::string* pstrOut)
{
    pstrOut->erase();
    char ch = *psz;
    while (ch)
    {
        ++psz;
        if (ch < 0)
        {
            // A lead byte right before the terminator ends the string.
            pstrOut->append(1, ch);
            if (!*psz)
                break;
            pstrOut->append(1, *psz);
            ++psz;
        }
        else
        {
            if ((BYTE)(ch - 'A') <= 25)
                ch += 0x20;
            pstrOut->append(1, ch);
        }
        ch = *psz;
    }
}
#endif

void CStringCheck::CWordList::Clear()
{
    m_nCount = 0;
    m_listWord.clear();
}

#ifdef SRO_CLIENT
CStringCheck::CStringCheck(int nLanguage)
{
    m_nLanguage = nLanguage;
    Reset();
}
#else
CStringCheck::CStringCheck()
{
    m_nLanguage = 0;
    Reset();
}
#endif

CStringCheck::~CStringCheck()
{
    Reset();
}

void CStringCheck::Reset()
{
    m_WordList.Clear();
    m_listForbiddenPart[0].clear();
    m_listForbiddenPart[1].clear();
    m_mapForbiddenWord[0].clear();
    m_mapForbiddenWord[1].clear();
}

#ifdef SRO_CLIENT
// Inline in the client's LoadFromFile: steps over nCount tab-separated columns (the wide twin of
// the servers' CStringProcess::SkipColumns). A terminator counts as a column without moving.
static void SkipColumnsW(CStringProcessW* pLine, int nCount)
{
    if (nCount <= 0)
        return;
    int nSkipped = 0;
    for (;;)
    {
        if (pLine->m_nPos >= pLine->m_nLen)
            return;
        wchar_t ch = pLine->m_pszLine[pLine->m_nPos];
        if (ch)
        {
            ++pLine->m_nPos;
            if (ch != L'\t')
                continue;
        }
        if (pLine->m_nPos >= pLine->m_nLen)
            return;
        if (++nSkipped >= nCount)
            return;
    }
}

// Client 0x8C4A10
BOOL CStringCheck::LoadFromFile(const char* pszFile, IFileManager* pFileManager)
{
    memset(m_byCharTable, 0, sizeof(m_byCharTable));
    HANDLE hFile;
    DWORD dwSize;
    if (pFileManager)
    {
        hFile = pFileManager->Open(pszFile, GENERIC_READ, 0);
        if (hFile == INVALID_HANDLE_VALUE)
            return FALSE;
        dwSize = pFileManager->GetFileSize(hFile, NULL);
    }
    else
    {
        hFile = CreateFileA(pszFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                            NULL);
        if (hFile == INVALID_HANDLE_VALUE)
            return FALSE;
        dwSize = GetFileSize(hFile, NULL);
    }
    int nChars = (int)(dwSize >> 1);
    wchar_t* pwszText = new wchar_t[nChars + 1];
    DWORD dwRead;
    if (pFileManager)
        pFileManager->Read(hFile, pwszText, dwSize, &dwRead);
    else
        ReadFile(hFile, pwszText, dwSize, &dwRead, NULL);
    pwszText[nChars] = 0;

    // The text after the byte order mark, read in place.
    CStringLineReaderW reader(FALSE, FALSE);
    reader.Attach(pwszText + 1, nChars - 1);
    STRING_SEPARATORS_W separators;
    separators.Add(L'\0', 0);
    separators.Add(L'\t', 0);
    separators.Add(L'\r', 0);

    // The columns of the language come after 6 per earlier language (the client's language order).
    int nSkip = 0;
    switch (m_nLanguage)
    {
    case 0:  nSkip = 0;  break;
    case 1:  nSkip = 6;  break;
    case 2:  nSkip = 12; break;
    case 3:  nSkip = 18; break;
    case 4:  nSkip = 24; break;
    case 5:  nSkip = 30; break;
    case 7:  nSkip = 48; break;
    case 8:  nSkip = 36; break;
    case 9:  nSkip = 42; break;
    case 10: nSkip = 54; break;
    case 11: nSkip = 60; break;
    }

    for (CStringProcessW* pLine = reader.NextNonEmptyLine(); pLine; pLine = reader.NextNonEmptyLine())
    {
        SkipColumnsW(pLine, nSkip);
        LWString strWord;
        LWString strToken;
        if (pLine->m_nPos >= pLine->m_nLen)
            continue;
        pLine->ReadToken(&strToken, &separators, false, false);
        // 0x8C4DAE: the token is lower-cased (the file writes #ALLOW_ID_TABLE and mixed-case words).
        AssignLowercase(&strWord, strToken.c_str());
        if (strWord == L"#allow_id_table")
        {
            // Character codes of the ANSI code page (above 255: lead byte, trail byte), set as
            // their UTF-16 code units.
            int nFirst = (WORD)pLine->ReadInt(NULL, true);
            int nLast = (WORD)pLine->ReadInt(NULL, true);
            WCHAR wch;
            for (int nCode = nFirst; nCode <= nLast; ++nCode)
            {
                char szMultiByte[2];
                if (nCode > 255)
                {
                    szMultiByte[0] = (char)(nCode >> 8);
                    szMultiByte[1] = (char)nCode;
                }
                else
                {
                    szMultiByte[0] = (char)nCode;
                    szMultiByte[1] = 0;
                }
                // The first character of the conversion (the original converts into one
                // character, which fails for a single-byte code after writing it); a code that
                // converts to nothing is skipped.
                WCHAR awch[2];
                if (!MultiByteToWideChar(CP_ACP, 0, szMultiByte, 2, awch, 2))
                    continue;
                wch = awch[0];
                m_byCharTable[wch >> 3] |= (BYTE)(1 << (wch & 7));
            }
            continue;
        }
        if (strWord.size() == 0)
            continue;
        int nColumn[4];
        nColumn[0] = pLine->ReadInt(NULL, true);
        nColumn[1] = pLine->ReadInt(NULL, true);
        nColumn[2] = pLine->ReadInt(NULL, true);
        nColumn[3] = pLine->ReadInt(NULL, true);
        for (int i = 0; i < 4; ++i)
        {
            if (nColumn[i] == 1)
                m_mapForbiddenWord[i].insert(StringCheckWordMap::value_type(strWord, true));
            else if (nColumn[i] == 2)
                m_listForbiddenPart[i].push_back(strWord);
        }
        // The rest of the line goes into the word and is not used.
        pLine->ReadToken(&strWord, &separators, false, false);
    }

    delete[] pwszText;
    if (pFileManager)
        pFileManager->Close(hFile);
    else
        CloseHandle(hFile);
    for (int i = 0; i < (int)sizeof(m_byCharTable); ++i)
        m_byCharTable[i] = (BYTE)~m_byCharTable[i];
    return TRUE;
}
#endif

#ifdef SRO_CLIENT
// Client 0x8C1660
void AssignLowercase(LWString* pstrOut, const wchar_t* psz)
{
    pstrOut->clear();
    for ( ; *psz; ++psz )
    {
        wchar_t ch = *psz;
        if ( ch >= L'A' && ch <= L'Z' )
            ch += L'a' - L'A';
        pstrOut->append(1, ch);
    }
}

// Client 0x8C0760
BOOL CStringCheck::AreCharsAllowed(const wchar_t* psz)
{
    for ( ; *psz; ++psz )
    {
        const WORD wCode = (WORD)*psz;
        if (m_byCharTable[wCode >> 3] & (1 << (wCode & 7)))
            return FALSE;
    }
    return TRUE;
}

// Client 0x8C3060
BOOL CStringCheck::ParseWords(const wchar_t* psz, CWordList* pList)
{
    if (!pList)
        pList = &m_WordList;
    wchar_t szWord[0x400];
    memset(szWord, 0, sizeof(szWord));
    if (psz)
    {
        // At most 1023 characters of the word are kept, as in the servers' copy (the original
        // overruns szWord with a longer word).
        wchar_t* pszOut = szWord;
        while (*psz != L' ' && *psz && pszOut < szWord + 0x3FF)
            *pszOut++ = *psz++;
    }
    pList->m_listWord.push_back(LWString(szWord, wcslen(szWord)));
    ++pList->m_nCount;
    if (!psz)
        return TRUE;
    while (*psz == L' ')
        ++psz;
    if (!*psz)
        return TRUE;
    return ParseWords(psz, pList);
}

// Client 0x8C3200
bool CStringCheck::ContainsForbiddenPart(StringCheckList& listPart, const LWString& strName)
{
    if (strName.size() == 0)
        return false;
    for (StringCheckList::iterator it = listPart.begin(); it != listPart.end(); ++it)
    {
        if (strName.find(it->c_str(), 0, it->size()) != LWString::npos)
            return true;
    }
    return false;
}

// Client 0x8C38C0
CStringCheck::CWordList* CStringCheck::SetWords(const LWString& strText)
{
    m_WordList.Clear();
    ParseWords(strText.c_str(), NULL);
    return &m_WordList;
}

// Client 0x8C3AE0
bool CStringCheck::ContainsForbiddenWord(const LWString& strName, StringCheckWordMap& mapWord)
{
    if (strName.size() == 0)
        return false;
    SetWords(strName);
    for (StringCheckList::iterator it = m_WordList.m_listWord.begin(); it != m_WordList.m_listWord.end(); ++it)
    {
        if (mapWord.find(*it) != mapWord.end())
            return true;
    }
    return false;
}

// Client 0x8C3CB0
bool CStringCheck::IsAllowedName(const LWString& strName)
{
    LWString strLower;
    AssignLowercase(&strLower, strName.c_str());
    if (!AreCharsAllowed(strLower.c_str()))
        return false;
    if (ContainsForbiddenPart(m_listForbiddenPart[0], strLower))
        return false;
    if (ContainsForbiddenWord(strLower, m_mapForbiddenWord[0]))
        return false;
    return true;
}

// Client 0x8C3DE0
bool CStringCheck::IsAllowedGuildName(const LWString& strName)
{
    LWString strLower;
    AssignLowercase(&strLower, strName.c_str());
    if (!AreCharsAllowed(strLower.c_str()))
        return false;
    if (ContainsForbiddenPart(m_listForbiddenPart[2], strLower))
        return false;
    if (ContainsForbiddenWord(strLower, m_mapForbiddenWord[2]))
        return false;
    return true;
}

// Client 0x8C3F10
bool CStringCheck::IsAllowedText(const LWString& strText)
{
    LWString strLower;
    AssignLowercase(&strLower, strText.c_str());
    if (ContainsForbiddenPart(m_listForbiddenPart[3], strLower))
        return false;
    if (ContainsForbiddenWord(strLower, m_mapForbiddenWord[3]))
        return false;
    return true;
}

// Client 0x8C4020
bool CStringCheck::IsBannedText(const LWString& strText)
{
    LWString strLower;
    AssignLowercase(&strLower, strText.c_str());
    if (ContainsForbiddenWord(strLower, m_mapForbiddenWord[1]))
        return true;
    if (ContainsForbiddenPart(m_listForbiddenPart[1], strLower))
        return true;
    return false;
}
#endif

#ifndef SRO_CLIENT
CStringCheck* CStringCheck::SetLanguage(int nLanguage)
{
    m_nLanguage = nLanguage;
    return this;
}

BOOL CStringCheck::LoadFromFile(const char* pszFile)
{
    memset(m_byCharTable, 0, sizeof(m_byCharTable));
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD dwSize = GetFileSize(hFile, NULL);
    WCHAR* pwszText = (WCHAR*)::operator new(dwSize);
    DWORD dwRead;
    ReadFile(hFile, pwszText, dwSize, &dwRead, NULL);
    // Skips the byte order mark.
    int nChars = (int)(dwSize >> 1) - 1;
    int nLen = WideCharToMultiByte(CP_ACP, 0, pwszText + 1, nChars, NULL, 0, NULL, NULL);
    char* pszText = (char*)::operator new(nLen + 1);
    WideCharToMultiByte(CP_ACP, 0, pwszText + 1, nChars, pszText, nLen, NULL, NULL);
    pszText[nLen] = 0;
    ::operator delete(pwszText);

    CStringLineReader reader;
    reader.Attach(pszText, nLen);
    STRING_SEPARATORS separators;
    separators.chLast = 0;
    separators.nCount = 0;
    separators.Add(0);
    separators.Add('\t');
    separators.Add('\r');

    int nSkip = 0;
    switch (m_nLanguage)
    {
    case 0:
        nSkip = 0;
        break;
    case 1:
        nSkip = 6;
        break;
    case 2:
        nSkip = 12;
        break;
    case 3:
        nSkip = 18;
        break;
    case 4:
        nSkip = 24;
        break;
    case 5:
        nSkip = 30;
        break;
    }

    for (CStringProcess* pLine = reader.NextNonEmptyLine(); pLine;
         pLine = reader.NextNonEmptyLine())
    {
        pLine->SkipColumns(nSkip);
        std::string strWord;
        std::string strToken;
        if (pLine->m_nPos >= pLine->m_nLen)
            continue;
        pLine->ReadToken(&strToken, &separators);
        String_ToLowerMbcs(strToken.c_str(), &strWord);
        if (strWord == "#allow_id_table")
        {
            int nFirst = (WORD)pLine->ReadInt();
            int nLast = (WORD)pLine->ReadInt();
            for (int nCode = nFirst; nCode <= nLast; ++nCode)
                m_byCharTable[nCode / 8] |= (BYTE)(1 << (nCode % 8));
            continue;
        }
        if (strWord.size() == 0)
            continue;
        int nColumn[4];
        nColumn[0] = pLine->ReadInt();
        nColumn[1] = pLine->ReadInt();
        nColumn[2] = pLine->ReadInt();
        nColumn[3] = pLine->ReadInt();
        for (int i = 0; i < 4; ++i)
        {
            if (nColumn[i] == 1)
            {
                bool bForbidden = true;
                m_mapForbiddenWord[i].insert(std::pair<std::string, bool>(strWord, bForbidden));
            }
            else if (nColumn[i] == 2)
            {
                m_listForbiddenPart[i].push_back(strWord);
            }
        }
        // The rest of the line goes into the word and is not used.
        pLine->ReadToken(&strWord, &separators);
    }

    ::operator delete(pszText);
    CloseHandle(hFile);
    for (int i = 0; i < (int)sizeof(m_byCharTable); ++i)
        m_byCharTable[i] = (BYTE)~m_byCharTable[i];
    return TRUE;
}

bool CStringCheck::IsAllowedName(const std::string& strName)
{
    std::string strLower;
    String_ToLowerMbcs(strName.c_str(), &strLower);
    if (!AreCharsAllowed(strLower.c_str()))
        return false;
    if (ContainsForbiddenPart(m_listForbiddenPart[0], strLower))
        return false;
    if (ContainsForbiddenWord(strLower, m_mapForbiddenWord[0]))
        return false;
    return true;
}

BOOL CStringCheck::AreCharsAllowed(const char* psz)
{
    const BYTE* p = (const BYTE*)psz;
    BYTE ch = *p;
    while (ch)
    {
        ++p;
        DWORD dwCode;
        if (ch & 0x80)
        {
            // A lead byte at the end is checked with the terminator as trail byte and ends the
            // loop (the original stepped over the terminator).
            dwCode = (ch << 8) | *p;
            if (*p)
                ++p;
        }
        else
        {
            dwCode = ch;
        }
        if (m_byCharTable[dwCode >> 3] & (1 << (dwCode % 8)))
            return FALSE;
        ch = *p;
    }
    return TRUE;
}

bool CStringCheck::ContainsForbiddenPart(std::list<std::string>& listPart,
                                         const std::string& strName)
{
    if (strName.size() == 0)
        return false;
    for (std::list<std::string>::iterator it = listPart.begin(); it != listPart.end(); ++it)
    {
        size_t nLeft = strName.size();
        if (nLeft < it->size())
            continue;
        char szPart[0x100];
        strcpy_s(szPart, sizeof(szPart), it->c_str());
        const char* p = strName.c_str();
        if (!*p)
            continue;
        do
        {
            size_t nPart = it->size();
            if (nLeft < nPart || nLeft == 0)
                break;
            char szSub[0x100];
            memcpy(szSub, p, nPart);
            szSub[nPart] = 0;
            if (_stricmp(szSub, szPart) == 0)
                return true;
            if (*p & 0x80)
            {
                p += 2;
                nLeft -= 2;
            }
            else
            {
                p += 1;
                nLeft -= 1;
            }
        } while (nLeft != 0 && *p);
    }
    return false;
}

bool CStringCheck::ContainsForbiddenWord(const std::string& strName,
                                         stdext::hash_map<std::string, bool>& mapWord)
{
    if (strName.size() == 0)
        return false;
    SetWords(strName);
    for (std::list<std::string>::iterator it = m_WordList.m_listWord.begin();
         it != m_WordList.m_listWord.end(); ++it)
    {
        if (mapWord.find(*it) != mapWord.end())
            return true;
    }
    return false;
}

CStringCheck::CWordList* CStringCheck::SetWords(const std::string& strText)
{
    m_WordList.Clear();
    ParseWords(strText.c_str(), NULL);
    return &m_WordList;
}

BOOL CStringCheck::ParseWords(const char* psz, CWordList* pList)
{
    if (!pList)
        pList = &m_WordList;
    char szWord[0x400];
    memset(szWord, 0, sizeof(szWord));
    if (psz)
    {
        // A longer word than szWord holds is cut (the rest is skipped).
        char* pszOut = szWord;
        while (*psz != ' ' && *psz)
        {
            if (pszOut < szWord + sizeof(szWord) - 1)
                *pszOut++ = *psz;
            ++psz;
        }
    }
    std::string strWord;
    strWord.assign(szWord, strlen(szWord));
    pList->m_listWord.push_back(strWord);
    ++pList->m_nCount;
    while (psz && *psz == ' ')
        ++psz;
    if (!psz || !*psz)
        return TRUE;
    return ParseWords(psz, pList);
}
#endif
