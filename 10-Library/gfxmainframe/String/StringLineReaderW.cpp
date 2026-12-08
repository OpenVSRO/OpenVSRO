#include "StringLineReaderW.h"

#include <string.h>

// 0xB9D250
wchar_t* CStringLineReaderW::NextLineEnd(wchar_t* psz)
{
    if (m_nRemain <= 0)
    {
        m_bEnd = true;
        return psz;
    }
    for (;;)
    {
        --m_nRemain;
        wchar_t ch = *psz;
        if (!ch)
            return psz + 1;
        if (m_bSingleBreaks)
        {
            if (ch == L'\r')
            {
                if (psz[1] != L'\n')
                {
                    *psz = 0;
                    return psz + 1;
                }
                *psz = L'\t';
            }
            else if (ch == L'\n')
            {
                if (psz[1] != L'\r')
                {
                    *psz = 0;
                    return psz + 1;
                }
                *psz = L'\t';
            }
        }
        else if (ch == L'\r' && psz[1] == L'\n')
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

// 0xB9D2E0
CStringProcessW* CStringLineReaderW::ReadLine()
{
    bool bDone = m_bInComment != true;
    wchar_t* pszLine = m_pszCursor;
    m_pszCursor = NextLineEnd(pszLine);
    if (m_bEnd != true)
    {
        for (;;)
        {
            BOOL bAtStart = TRUE;
            ++m_nLine;
            m_Line.m_pszLine = pszLine;
            m_Line.m_nLen = pszLine ? (int)wcslen(pszLine) : 0;
            m_Line.m_nPos = 0;
            if (m_bInComment)
            {
                while (m_Line.m_nPos < m_Line.m_nLen && m_Line.m_pszLine[m_Line.m_nPos])
                {
                    if (m_Line.m_pszLine[m_Line.m_nPos] != L'*')
                    {
                        ++m_Line.m_nPos;
                        continue;
                    }
                    if (m_Line.m_nPos < m_Line.m_nLen)
                        ++m_Line.m_nPos;
                    wchar_t ch = 0;
                    if (m_Line.m_nPos < m_Line.m_nLen)
                        ch = m_Line.m_pszLine[m_Line.m_nPos++];
                    if (ch == L'/')
                    {
                        m_bInComment = false;
                        bDone = true;
                        pszLine = m_Line.m_pszLine + m_Line.m_nPos;
                    }
                    break;
                }
            }
            else
            {
                // Only the first '/' of the line is looked at.
                while (m_Line.m_nPos < m_Line.m_nLen && m_Line.m_pszLine[m_Line.m_nPos])
                {
                    if (m_Line.m_pszLine[m_Line.m_nPos] != L'/')
                    {
                        ++m_Line.m_nPos;
                        continue;
                    }
                    int nSlash = m_Line.m_nPos;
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
                    wchar_t ch = 0;
                    if (m_Line.m_nPos < m_Line.m_nLen)
                        ch = m_Line.m_pszLine[m_Line.m_nPos++];
                    if (ch == L'*')
                    {
                        m_Line.m_nPos = nSlash > m_Line.m_nLen ? 0 : nSlash;
                        if (m_Line.m_nPos < m_Line.m_nLen)
                            m_Line.m_pszLine[m_Line.m_nPos] = 0;
                        m_bInComment = true;
                    }
                    else if (ch == L'/' && bAtStart)
                    {
                        m_Line.m_nPos = nSlash > m_Line.m_nLen ? 0 : nSlash;
                        if (m_Line.m_nPos < m_Line.m_nLen)
                            m_Line.m_pszLine[m_Line.m_nPos] = 0;
                    }
                    break;
                }
            }
            m_Line.m_pszLine = pszLine;
            m_Line.m_nLen = pszLine ? (int)wcslen(pszLine) : 0;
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

// 0xB9D530
CStringProcessW* CStringLineReaderW::NextNonEmptyLine()
{
    CStringProcessW* pLine = ReadLine();
    if (!pLine)
        return NULL;
    for (;;)
    {
        if (m_bSkipBlanks)
            pLine->SkipBlanks();
        if (pLine->m_nPos < pLine->m_nLen && pLine->m_pszLine[pLine->m_nPos])
            return pLine;
        pLine = ReadLine();
        if (!pLine)
            return NULL;
    }
}
