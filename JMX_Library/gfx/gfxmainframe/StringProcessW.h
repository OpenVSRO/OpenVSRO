#pragma once

// StringProcessW.h: CStringProcessW, one line of a wide-character text file with a read position:
// the token reader of every client data loader (the Ref* / *Data text tables, the scripts, the
// interface files). The wide-character twin of the shared CStringProcess (BSLib/Util/
// StringCheck.h; the client has that one too, at 0x4012C0). The out-of-line members sit in the
// gfxmainframe library (0xB9CAB0..0xB9D790, StringProcessW.cpp; no path string, file name ours);
// the inline ones are header COMDATs placed with their first user (0x4E8D00..0x4E9580,
// 0x4FAAE0). Lines come from CStringLineReaderW (StringLineReaderW.h).

#include <windows.h>

#include "BSLib/PoolStl.h"                          // LWString
#include "gfx/gfxmainframe/StringSeparatorsW.h"

// CStringProcessW (vftable 0xD81C54, 1 slot), size 0x14.
class CStringProcessW
{
public:
    // 0x4E9560
    CStringProcessW()
        : m_pszLine(NULL)
        , m_nLen(0)
        , m_nPos(0)
    {
    }
    // 0x4E8D00 (inline copy; scalar deleting dtor 0x4E8D40)
    virtual ~CStringProcessW()                                                 // 0
    {
    }

    // 0x4E9280: the line to read (not copied); the position goes to 0. Returns the length (0
    // for NULL).
    int Attach(wchar_t* pszLine)
    {
        m_pszLine = pszLine;
        if (pszLine)
        {
            m_nLen = (int)wcslen(pszLine);
            m_nPos = 0;
            return m_nLen;
        }
        m_nLen = 0;
        m_nPos = 0;
        return 0;
    }
    // 0x4E8D10: the position (0 when nPos is past the end). Returns nPos.
    int SetPos(int nPos)
    {
        m_nPos = nPos > m_nLen ? 0 : nPos;
        return nPos;
    }
    // Inline only (name from the effect readers' assert "pStr->GetData() == ','"): the character
    // at the position, stepped over; 0 at the end (the position then stays).
    wchar_t GetData()
    {
        if (m_nPos >= m_nLen)
            return 0;
        return m_pszLine[m_nPos++];
    }
    // 0x4E8D30 (no caller; owner from its place between the inline members)
    void ResetPos()
    {
        m_nPos = 0;
    }
    // 0x4FAAE0: steps up to the next ch (and over it with bStepOver). FALSE at the end or at a
    // terminator; the position then stays there.
    bool SkipTo(wchar_t ch, bool bStepOver)
    {
        int nLen = m_nLen;
        for (;;)
        {
            int nPos = m_nPos;
            if (nPos >= nLen)
                return false;
            wchar_t c = m_pszLine[nPos];
            if (!c)
                return false;
            if (c == ch)
            {
                if (bStepOver && nPos < nLen)
                    m_nPos = nPos + 1;
                return true;
            }
            m_nPos = nPos + 1;
        }
    }
    // 0x9B1B80 (inline COMDAT placed with CPMLParser): how many times the character at the position
    // repeats from there (0 at the end); the position is kept.
    int CountRepeatedCharacter() const
    {
        int nCount = 0;
        if (m_nPos < m_nLen)
        {
            const wchar_t ch = m_pszLine[m_nPos];
            for (int nPos = m_nPos; nPos < m_nLen && m_pszLine[nPos] == ch; ++nPos)
                ++nCount;
        }
        return nCount;
    }
    // 0x9B1BB0 (inline COMDAT placed with CPMLParser): how many ch follow in a row from the position;
    // the position is kept.
    int CountConsecutiveCharacter(wchar_t ch) const
    {
        int nCount = 0;
        for (int nPos = m_nPos; nPos < m_nLen && m_pszLine[nPos] == ch; ++nPos)
            ++nCount;
        return nCount;
    }

    // 0xB9CBB0: steps over blanks (space and 1..0x10); TRUE when it moved.
    bool SkipBlanks();
    // 0xB9CBF0: a number follows (an optional sign, then a digit); the position is kept.
    bool IsNumberAhead(bool bSkipBlanks);
    // 0xB9CC80: a decimal or 0x hexadecimal number with an optional sign; 0 when none follows.
    // *pbValid (when not NULL) receives IsNumberAhead.
    int ReadInt(bool* pbValid, bool bSkipBlanks);
    // 0xB9CE10: a decimal 64-bit number with an optional sign (no hexadecimal).
    __int64 ReadInt64(bool* pbValid, bool bSkipBlanks);
    // 0xB9CF40: a real number follows (an optional sign, then a digit); the position is kept.
    bool IsRealAhead(bool bSkipBlanks);
    // 0xB9CFD0: <int>[.<digits>[E<int>]]; -1.0 when no number follows (*pbValid untouched).
    double ReadDouble(bool* pbValid, bool bSkipBlanks);
    // 0xB9D130
    float ReadFloat(bool* pbValid, bool bSkipBlanks);
    // 0xB9D150 (no caller): the 4 bytes of a float from 8 upper-case hex digits (first byte
    // first); *pbValid FALSE when fewer than 8 digits follow.
    float ReadFloatHex(bool* pbValid);
    // 0xB9D220 (no caller): ReadFloat with blanks skipped; -1.0 when no number follows.
    static float ReadFloatOrMinusOne(CStringProcessW* pLine);
    // 0xB9D580: the characters up to a separator (or the end) into *pstrToken when not NULL
    // (cleared first); a separator with its include flag ends the token after it. Every
    // separator met becomes pSeparators->chLast. With bTerminate the character after the token
    // is overwritten with 0 and stepped over. Always TRUE.
    BOOL ReadToken(LWString* pstrToken, STRING_SEPARATORS_W* pSeparators, bool bSkipBlanks,
                   bool bTerminate);
    // 0xB9D670 (no caller): the next blank-separated token equals psz.
    BOOL ReadTokenEquals(const wchar_t* psz);

    // 0xB9CAB0
    static bool IsBlank(wchar_t ch);
    // 0xB9CAE0
    static BOOL IsDigit(wchar_t ch, bool bHex);

public:
    wchar_t*    m_pszLine;      // +04
    int         m_nPos;         // +08
    int         m_nLen;         // +0C
    bool        m_bPositive;    // +10 sign of the last ReadInt / ReadInt64
};

C_ASSERT(sizeof(CStringProcessW) == (sizeof(void*) == 8 ? 32 : 0x14));
