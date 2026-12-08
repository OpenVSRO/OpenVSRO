#pragma once

#include <string.h>

#include "BSLib/PoolStl.h"

// Tokenizer of the launcher's text files (type.txt, launcher\refresources.txt,
// launcher\reflinkurl.txt and the UTF-16 text tables after their conversion to ANSI). The
// parser cuts the buffer it is given into lines in place (line ends and comments are overwritten
// with 0) and hands out one CTextLine at a time; callers take tokens from the line.

// Separator set of CTextLine::GetToken (0xD0 bytes, built on the stack by every caller).
struct TEXT_SEPARATORS
{
    TEXT_SEPARATORS()
        : byLast(0)
        , nCount(0)
    {
    }

    // 0x438310: adds ch with its flag (0: ends a token; otherwise kept in the token). A
    // character already in the set only becomes byLast (its flag is not changed). FALSE when
    // the set is full (100) or ch was there.
    bool Add(char ch, BYTE byFlag);

    char    byLast;             // +0   last separator met
    char    achChars[100];      // +1
    BYTE    abyFlags[100];      // +65
    int     nCount;             // +CC
};

C_ASSERT(FIELD_OFFSET(TEXT_SEPARATORS, abyFlags) == 0x65);
C_ASSERT(FIELD_OFFSET(TEXT_SEPARATORS, nCount) == 0xCC);
C_ASSERT(sizeof(TEXT_SEPARATORS) == 0xD0);

// One line of the parser (RTTI name CStringProcess, vftable 0x493cc0 with only the deleting
// destructor 0x438010; 0x14 bytes). The callers read the members directly.
class CTextLine
{
public:
    CTextLine()
        : m_pszText(NULL)
        , m_nPos(0)
        , m_nLength(0)
    {
    }
    virtual ~CTextLine()
    {
    }

    // 0x4479f0: copies characters from the position into *pstrToken (when not NULL; cleared
    // first) until a separator of flag 0 or a 0 byte; with bSkipSpaces the spaces before it are
    // skipped first. Every separator met becomes pSeparators->byLast. With bTerminate the
    // character that ended the token is overwritten with 0 and skipped. Always TRUE.
    BOOL GetToken(LString* pstrToken, TEXT_SEPARATORS* pSeparators, bool bSkipSpaces,
                  bool bTerminate);
    // 0x447580: reads a decimal or "0x" hexadecimal integer with an optional sign. *pbValid
    // (when not NULL) receives IsNumber's result; 0 when there is no number.
    int GetInt(bool* pbValid, bool bSkipSpaces);
    // 0x447500: whether a number (optional sign, then a digit) follows; the position is kept.
    bool IsNumber(bool bSkipSpaces);
    // 0x4474c0: skips spaces (IsSpace); true when one was skipped.
    bool SkipSpaces();

    // 0x447460: ' ' and the control characters 1..16.
    static BOOL __stdcall IsSpace(char ch);

    // Moves past the next ch (stops at a 0 byte or the end of the line). Inlined into the
    // loaders of type.txt, refresources.txt and reflinkurl.txt.
    void SkipPast(char ch)
    {
        while (m_nPos < m_nLength)
        {
            char chCur = m_pszText[m_nPos];
            if (chCur == 0)
                break;
            if (chCur == ch)
            {
                Advance();
                break;
            }
            ++m_nPos;
        }
    }

    // Attaches the line text: position 0, length strlen (0 for NULL).
    void Attach(char* pszText)
    {
        m_pszText = pszText;
        m_nLength = pszText ? (int)strlen(pszText) : 0;
        m_nPos = 0;
    }
    // One character forward unless at the end.
    void Advance()
    {
        if (m_nPos < m_nLength)
            ++m_nPos;
    }
    // Sets the position; beyond the end it becomes 0.
    void SetPos(int nPos)
    {
        m_nPos = nPos > m_nLength ? 0 : nPos;
    }

    char*   m_pszText;          // +4
    int     m_nPos;             // +8
    int     m_nLength;          // +C
    bool    m_bPositive;        // +10  sign of the last GetInt
};

C_ASSERT(sizeof(CTextLine) == 0x14);

// The line source (0x3C bytes, always a local of its caller; its destructor 0x4380b0 is the
// generated one). bLineStartComments, bAnyLineEnd and bSkipSpaces are TRUE for type.txt and the
// refresources / reflinkurl files, FALSE / FALSE / TRUE for the UTF-16 text tables.
class CTextParser
{
public:
    CTextParser(char* pszText, int nLength, bool bLineStartComments = true,
                BOOL bAnyLineEnd = TRUE, BOOL bSkipSpaces = TRUE)
        : m_pszText(pszText)
        , m_pszNext(pszText)
        , m_nLength(nLength)
        , m_nRemain(nLength)
        , m_bEnd(pszText == NULL)
        , m_bInComment(false)
        , m_nLineCount(0)
        , m_bLineStartComments(bLineStartComments)
        , m_bAnyLineEnd(bAnyLineEnd)
        , m_bSkipSpaces(bSkipSpaces)
    {
    }

    // 0x4479a0: the next line with text (after the leading spaces when m_bSkipSpaces); NULL at
    // the end of the buffer.
    CTextLine* NextLine();

protected:
    // 0x447770: the next line with the comments removed; NULL at the end of the buffer.
    CTextLine* ReadLine();
    // 0x4476e0: cuts the line at pszLine (m_nRemain characters left) and returns the start of
    // the next one; sets m_bEnd when nothing is left.
    char* CutLine(char* pszLine);

    char*       m_pszText;              // +0
    char*       m_pszNext;              // +4   start of the next line
    int         m_nLength;              // +8
    int         m_nRemain;              // +C   characters not cut yet
    DWORD       m_dw10;                 // +10  never used
    CTextLine   m_Line;                 // +14
    bool        m_bEnd;                 // +28
    bool        m_bInComment;           // +29  inside /* */
    int         m_nLineCount;           // +2C  counted, never read
    bool        m_bLineStartComments;   // +30  "//" only at the start of a line
    BOOL        m_bAnyLineEnd;          // +34  CR or LF alone also ends a line (else only CR LF)
    BOOL        m_bSkipSpaces;          // +38
};

C_ASSERT(sizeof(CTextParser) == 0x3C);
