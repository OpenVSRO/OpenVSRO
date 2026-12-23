#include "gfx/gfxmainframe/StringProcessW.h"

#include <ctype.h>
#include <string.h>

// 0xB9CAB0
bool CStringProcessW::IsBlank(wchar_t ch)
{
    return ch == L' ' || (ch && ch <= 0x10);
}

// 0xB9CAE0. isdigit gets the whole UTF-16 value (as in the binary; the CRT table lookup is only
// defined up to 0xFF).
BOOL CStringProcessW::IsDigit(wchar_t ch, bool bHex)
{
    if (isdigit(ch))
        return TRUE;
    if (bHex)
    {
        if (ch >= L'a' && ch <= L'f')
            return TRUE;
        if ((unsigned short)(ch - L'A') <= 5)
            return TRUE;
    }
    return FALSE;
}

// 0xB9CBB0
bool CStringProcessW::SkipBlanks()
{
    int nLen = m_nLen;
    bool bMoved = false;
    while (m_nPos < nLen)
    {
        wchar_t ch = m_pszLine[m_nPos];
        if (!ch || !IsBlank(ch))
            break;
        ++m_nPos;
        bMoved = true;
    }
    return bMoved;
}

// 0xB9CBF0. Not in the original (fix): the sign and the digit tests look at the whole character, as IsRealAhead
// does (the original compared the low byte only, so any character xx2D / xx2B counted as a sign and
// a character whose low byte is a digit as a number start).
bool CStringProcessW::IsNumberAhead(bool bSkipBlanks)
{
    bool bNumber = false;
    int nSaved = m_nPos;
    if (bSkipBlanks)
        SkipBlanks();
    int nDigit;
    int nPos = m_nPos;
    int nLen = m_nLen;
    if (nPos < nLen)
    {
        wchar_t ch = m_pszLine[nPos];
        m_nPos = ++nPos;
        if (ch == L'-' || ch == L'+')
        {
            wchar_t chNext;
            if (nPos < nLen)
            {
                chNext = m_pszLine[nPos];
                m_nPos = nPos + 1;
            }
            else
            {
                chNext = 0;
            }
            nDigit = chNext >= L'0' && chNext <= L'9';
        }
        else
        {
            nDigit = ch >= L'0' && ch <= L'9';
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

// 0xB9CC80
int CStringProcessW::ReadInt(bool* pbValid, bool bSkipBlanks)
{
    m_bPositive = true;
    bool bNumber = IsNumberAhead(bSkipBlanks);
    int nValue = 0;
    if (pbValid)
        *pbValid = bNumber;
    if (!bNumber)
        return 0;
    int nFirst = 0;
    bool bHex = false;
    int nChars = 0;
    if (bSkipBlanks)
        SkipBlanks();
    const wchar_t* pszNumber = m_pszLine + m_nPos;
    while (m_nPos < m_nLen)
    {
        wchar_t ch = m_pszLine[m_nPos];
        if (!ch)
            break;
        if ((ch == L'x' || ch == L'X') && nChars == 1)
        {
            nFirst = 2;
            bHex = true;
        }
        else if (!IsDigit(ch, bHex))
        {
            if (nChars)
                break;
            if (ch == L'-')
                m_bPositive = false;
            else if (ch != L'+')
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
            wchar_t ch = pszNumber[i];
            int nDigit;
            if ((unsigned short)(ch - L'a') <= 5)
                nDigit = ch - (L'a' - 10);
            else if ((unsigned short)(ch - L'A') <= 5)
                nDigit = ch - (L'A' - 10);
            else
                nDigit = ch - L'0';
            nValue += nFactor * nDigit;
            nFactor *= 16;
        }
    }
    else
    {
        for (int i = nChars - 1; i >= nFirst; --i)
        {
            nValue += nFactor * (pszNumber[i] - L'0');
            nFactor *= 10;
        }
    }
    if (!m_bPositive)
        return -nValue;
    return nValue;
}

// 0xB9CE10
__int64 CStringProcessW::ReadInt64(bool* pbValid, bool bSkipBlanks)
{
    m_bPositive = true;
    bool bNumber = IsNumberAhead(bSkipBlanks);
    if (pbValid)
        *pbValid = bNumber;
    if (!bNumber)
        return 0;
    int nChars = 0;
    bool bSign = false;
    __int64 nValue = 0;
    if (bSkipBlanks)
        SkipBlanks();
    const wchar_t* pszNumber = m_pszLine + m_nPos;
    while (m_nPos < m_nLen)
    {
        wchar_t ch = m_pszLine[m_nPos];
        if (!ch)
            break;
        if (!isdigit(ch))
        {
            if (nChars)
                break;
            if (ch == L'-')
                m_bPositive = false;
            else if (ch != L'+')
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
        nValue += (__int64)(pszNumber[i] - L'0') * nFactor;
        nFactor *= 10;
    }
    if (!m_bPositive)
        return -nValue;
    return nValue;
}

// 0xB9CF40: as IsNumberAhead, but the sign test and isdigit see the whole character.
bool CStringProcessW::IsRealAhead(bool bSkipBlanks)
{
    bool bNumber = false;
    int nSaved = m_nPos;
    if (bSkipBlanks)
        SkipBlanks();
    int nDigit;
    int nPos = m_nPos;
    int nLen = m_nLen;
    if (nPos < nLen)
    {
        wchar_t ch = m_pszLine[nPos];
        m_nPos = ++nPos;
        if (ch == L'-' || ch == L'+')
        {
            if (nPos < nLen)
            {
                ch = m_pszLine[nPos];
                m_nPos = nPos + 1;
            }
            else
            {
                ch = 0;
            }
        }
        nDigit = isdigit(ch);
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

// 0xB9CFD0. The sign comes from ReadInt; the fraction and the exponent work on the absolute
// value.
// Not in the original (fix): the exponent is accepted after the integer part too and in either case, and
// its validity goes to a local flag; a failed read clears *pbValid. The original reads it only after
// a fraction and an upper-case 'E', into the caller's flag, and leaves *pbValid unwritten on failure.
double CStringProcessW::ReadDouble(bool* pbValid, bool bSkipBlanks)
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
    if (m_nPos < m_nLen && m_pszLine[m_nPos] == L'.')
    {
        m_nPos = m_nPos + 1;
        double dFraction = 0.1;
        wchar_t ch;
        for (;;)
        {
            ch = m_nPos < m_nLen ? m_pszLine[m_nPos] : 0;
            if (!isdigit(ch))
                break;
            if (m_nPos < m_nLen)
                ++m_nPos;
            int nDigit = ch - L'0';
            dValue = (double)nDigit * dFraction + dValue;
            dFraction = dFraction / 10.0;
        }
    }
    if (m_nPos < m_nLen && (m_pszLine[m_nPos] == L'E' || m_pszLine[m_nPos] == L'e'))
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

// 0xB9D130
float CStringProcessW::ReadFloat(bool* pbValid, bool bSkipBlanks)
{
    return (float)ReadDouble(pbValid, bSkipBlanks);
}

// 0xB9D150. The digit tests look at the low byte of each character; the high nibble of a byte
// is stored before its second digit is checked.
float CStringProcessW::ReadFloatHex(bool* pbValid)
{
    SkipBlanks();
    int nLen = m_nLen;
    float fValue = 0.0f;
    BYTE* pbyOut = (BYTE*)&fValue;
    int nBytes = 0;
    while (m_nPos < nLen)
    {
        const wchar_t* psz = m_pszLine;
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

// 0xB9D220
float CStringProcessW::ReadFloatOrMinusOne(CStringProcessW* pLine)
{
    bool bValid;
    float fValue = pLine->ReadFloat(&bValid, true);
    if (!bValid)
        return -1.0f;
    return fValue;
}

// 0xB9D580
BOOL CStringProcessW::ReadToken(LWString* pstrToken, STRING_SEPARATORS_W* pSeparators,
                                bool bSkipBlanks, bool bTerminate)
{
    if (pstrToken)
        pstrToken->erase();
    if (bSkipBlanks)
        SkipBlanks();
    for (;;)
    {
        wchar_t ch = m_nPos < m_nLen ? m_pszLine[m_nPos] : 0;
        int i = 0;
        if (pSeparators->nCount > 0)
        {
            const wchar_t* p = pSeparators->szChar;
            while (*p != ch)
            {
                ++p;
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
            const wchar_t* p = pSeparators->szChar;
            while (*p != ch)
            {
                ++p;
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

// 0xB9D670
BOOL CStringProcessW::ReadTokenEquals(const wchar_t* psz)
{
    STRING_SEPARATORS_W separators;
    separators.Add(L' ', 0);
    LWString strToken;
    ReadToken(&strToken, &separators, true, false);
    return wcscmp(strToken.c_str(), psz) == 0;
}
