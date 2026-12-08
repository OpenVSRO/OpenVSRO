#include <windows.h>

#include "TextParser.h"

#include <ctype.h>

namespace
{
    // 0x447480: a decimal digit, or with bHex also a..f / A..F.
    BOOL IsDigit(char ch, bool bHex)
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
}

bool TEXT_SEPARATORS::Add(char ch, BYTE byFlag)
{
    if (nCount >= 100)
        return false;
    for (int i = 0; i < nCount; ++i)
    {
        if (achChars[i] == ch)
        {
            byLast = ch;
            return false;
        }
    }
    achChars[nCount] = ch;
    abyFlags[nCount] = byFlag;
    ++nCount;
    return true;
}

BOOL __stdcall CTextLine::IsSpace(char ch)
{
    return ch == ' ' || (ch > 0 && ch <= 16);
}

bool CTextLine::SkipSpaces()
{
    bool bSkipped = false;
    while (m_nPos < m_nLength)
    {
        char ch = m_pszText[m_nPos];
        if (ch == 0 || !IsSpace(ch))
            break;
        ++m_nPos;
        bSkipped = true;
    }
    return bSkipped;
}

bool CTextLine::IsNumber(bool bSkipSpaces)
{
    int nPos = m_nPos;
    if (bSkipSpaces)
        SkipSpaces();

    int nDigit;
    if (m_nPos >= m_nLength)
    {
        nDigit = 0;
    }
    else
    {
        char ch = m_pszText[m_nPos++];
        if (ch == '-' || ch == '+')
        {
            char chNext = 0;
            if (m_nPos < m_nLength)
                chNext = m_pszText[m_nPos++];
            nDigit = chNext;
        }
        else
        {
            nDigit = (BYTE)ch;
        }
    }
    bool bNumber = isdigit(nDigit) != 0;
    SetPos(nPos);
    return bNumber;
}

int CTextLine::GetInt(bool* pbValid, bool bSkipSpaces)
{
    m_bPositive = true;
    bool bNumber = IsNumber(bSkipSpaces);
    if (pbValid)
        *pbValid = bNumber;
    if (!bNumber)
        return 0;

    int nFirst = 0;         // index of the first digit
    int nCount = 0;
    bool bHex = false;
    int nValue = 0;
    if (bSkipSpaces)
        SkipSpaces();
    const char* pszNumber = m_pszText + m_nPos;
    while (m_nPos < m_nLength)
    {
        char ch = m_pszText[m_nPos];
        if (ch == 0)
            break;
        if ((ch == 'x' || ch == 'X') && nCount == 1)
        {
            nFirst = nCount + 1;
            bHex = true;
        }
        else if (!IsDigit(ch, bHex))
        {
            if (nCount != 0)
                break;
            if (ch == '-')
                m_bPositive = false;
            else if (ch != '+')
                break;
            nFirst = 1;
        }
        Advance();
        ++nCount;
    }

    int nFactor = 1;
    if (bHex)
    {
        for (int i = nCount - 1; i >= nFirst; --i)
        {
            char ch = pszNumber[i];
            if ((BYTE)(ch - 'a') <= 5)
                ch -= 'a' - 10;
            else if ((BYTE)(ch - 'A') <= 5)
                ch -= 'A' - 10;
            else
                ch -= '0';
            nValue += ch * nFactor;
            nFactor *= 16;
        }
    }
    else
    {
        for (int i = nCount - 1; i >= nFirst; --i)
        {
            nValue += (pszNumber[i] - '0') * nFactor;
            nFactor *= 10;
        }
    }
    if (!m_bPositive)
        nValue = -nValue;
    return nValue;
}

BOOL CTextLine::GetToken(LString* pstrToken, TEXT_SEPARATORS* pSeparators, bool bSkipSpaces,
                         bool bTerminate)
{
    if (pstrToken)
        pstrToken->erase(pstrToken->begin(), pstrToken->end());
    if (bSkipSpaces)
        SkipSpaces();

    char ch = m_nPos < m_nLength ? m_pszText[m_nPos] : 0;
    int i = 0;
    for (; i < pSeparators->nCount; ++i)
    {
        if (pSeparators->achChars[i] == ch)
            break;
    }
    if (i < pSeparators->nCount)
    {
        pSeparators->byLast = ch;
        if (pSeparators->abyFlags[i] == 0)
            goto end;
    }
    while (ch != 0)
    {
        if (pstrToken)
            pstrToken->append(1, ch);
        Advance();
        // The separator test is repeated for the character just taken (only byLast changes).
        for (i = 0; i < pSeparators->nCount; ++i)
        {
            if (pSeparators->achChars[i] == ch)
            {
                pSeparators->byLast = ch;
                break;
            }
        }

        ch = m_nPos < m_nLength ? m_pszText[m_nPos] : 0;
        for (i = 0; i < pSeparators->nCount; ++i)
        {
            if (pSeparators->achChars[i] == ch)
                break;
        }
        if (i < pSeparators->nCount)
        {
            pSeparators->byLast = ch;
            if (pSeparators->abyFlags[i] == 0)
                break;
        }
    }

end:
    if (bTerminate)
    {
        if (m_nPos < m_nLength)
            m_pszText[m_nPos] = 0;
        SetPos(m_nPos + 1);
    }
    return TRUE;
}

char* CTextParser::CutLine(char* pszLine)
{
    if (m_nRemain <= 0)
    {
        m_bEnd = true;
        return pszLine;
    }
    char* p = pszLine;
    do
    {
        --m_nRemain;
        char ch = *p;
        if (ch == 0)
            return p + 1;
        if (m_bAnyLineEnd)
        {
            // CR LF / LF CR: the first becomes a tab, the second ends the line.
            if (ch == '\r')
            {
                if (p[1] != '\n')
                {
                    *p = 0;
                    return p + 1;
                }
                *p = '\t';
            }
            else if (ch == '\n')
            {
                if (p[1] != '\r')
                {
                    *p = 0;
                    return p + 1;
                }
                *p = '\t';
            }
        }
        else if (ch == '\r' && p[1] == '\n')
        {
            p[0] = 0;
            p[1] = 0;
            --m_nRemain;
            return p + 2;
        }
        ++p;
    }
    while (m_nRemain > 0);
    *p = 0;
    return p;
}

CTextLine* CTextParser::ReadLine()
{
    bool bComplete = m_bInComment != true;
    char* pszLine = m_pszNext;
    m_pszNext = CutLine(pszLine);
    while (m_bEnd != true)
    {
        BOOL bLineComment = TRUE;
        ++m_nLineCount;
        m_Line.Attach(pszLine);
        int nLength = m_Line.m_nLength;
        if (!m_bInComment)
        {
            // The first '/' decides: "/*" starts a comment, "//" ends the line (with
            // m_bLineStartComments only when nothing but spaces is before it).
            while (m_Line.m_nPos < nLength && m_Line.m_pszText[m_Line.m_nPos] != 0)
            {
                if (m_Line.m_pszText[m_Line.m_nPos] != '/')
                {
                    ++m_Line.m_nPos;
                    continue;
                }
                int nSlash = m_Line.m_nPos;
                if (m_bLineStartComments)
                {
                    m_Line.m_nPos = 0;
                    m_Line.SkipSpaces();
                    if (nSlash != m_Line.m_nPos)
                        bLineComment = FALSE;
                    m_Line.SetPos(nSlash);
                }
                m_Line.Advance();
                if (m_Line.m_nPos < m_Line.m_nLength)
                {
                    char ch = m_Line.m_pszText[m_Line.m_nPos++];
                    if (ch == '*')
                    {
                        m_Line.SetPos(nSlash);
                        if (m_Line.m_nPos < m_Line.m_nLength)
                            m_Line.m_pszText[m_Line.m_nPos] = 0;
                        m_bInComment = true;
                    }
                    else if (ch == '/' && bLineComment)
                    {
                        m_Line.SetPos(nSlash);
                        if (m_Line.m_nPos < m_Line.m_nLength)
                            m_Line.m_pszText[m_Line.m_nPos] = 0;
                    }
                }
                break;
            }
        }
        else
        {
            // Inside a comment the first '*' decides: "*/" ends it and the line goes on after.
            while (m_Line.m_nPos < nLength && m_Line.m_pszText[m_Line.m_nPos] != 0)
            {
                if (m_Line.m_pszText[m_Line.m_nPos] != '*')
                {
                    ++m_Line.m_nPos;
                    continue;
                }
                if (m_Line.m_nPos < nLength)
                    ++m_Line.m_nPos;
                if (m_Line.m_nPos < m_Line.m_nLength)
                {
                    char ch = m_Line.m_pszText[m_Line.m_nPos++];
                    if (ch == '/')
                    {
                        pszLine = m_Line.m_pszText + m_Line.m_nPos;
                        m_bInComment = false;
                        bComplete = true;
                    }
                }
                break;
            }
        }
        m_Line.Attach(pszLine);
        if (bComplete)
            break;

        pszLine = m_pszNext;
        m_pszNext = CutLine(pszLine);
    }
    return m_bEnd ? NULL : &m_Line;
}

CTextLine* CTextParser::NextLine()
{
    CTextLine* pLine = ReadLine();
    while (pLine)
    {
        if (m_bSkipSpaces)
            pLine->SkipSpaces();
        if (pLine->m_nPos < pLine->m_nLength && pLine->m_pszText[pLine->m_nPos] != 0)
            return pLine;
        pLine = ReadLine();
    }
    return NULL;
}
