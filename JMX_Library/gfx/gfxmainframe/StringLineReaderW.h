#pragma once

// StringLineReaderW.h: CStringLineReaderW, splits a wide-character text buffer into lines in
// place for CStringProcessW (StringProcessW.h): the wide-character twin of the shared
// CStringLineReader (BSLib/Util/StringCheck.h), same layout. No RTTI and no name in the binary
// (class name ours). Out-of-line members in StringProcessW.cpp's obj (0xB9D250..0xB9D570), here
// in their own file; the constructor, Attach and the destructor are inline (0x4E9740, 0x4E92C0,
// 0x4E8D90 / 0x4E8FC0).

#include <windows.h>

#include "gfx/gfxmainframe/StringProcessW.h"

// CStringLineReaderW (0x3C bytes).
class CStringLineReaderW
{
public:
    // 0x4E9740
    CStringLineReaderW(BOOL bSingleBreaks, BOOL bSkipBlanks)
    {
        m_bSingleBreaks = bSingleBreaks;
        m_bSkipBlanks = bSkipBlanks;
        m_pszText = NULL;
        m_pszCursor = NULL;
        m_nSize = 0;
        m_bEnd = true;
        m_nRemain = 0;
        m_bInComment = false;
        m_nLine = 0;
        m_bCommentAtStart = false;
    }
    // 0x4E8D90 and 0x4E8FC0 (two identical copies, no caller: referenced by unwind data)
    ~CStringLineReaderW()
    {
    }

    // 0x4E92C0: the buffer (nSize characters plus a terminator) is changed while reading.
    void Attach(wchar_t* pszText, int nSize)
    {
        m_pszText = pszText;
        m_pszCursor = pszText;
        m_nSize = nSize;
        m_bEnd = pszText == NULL;
        m_nRemain = nSize;
        m_bInComment = false;
        m_nLine = 0;
        m_bCommentAtStart = false;
    }
    // 0xB9D2E0: the next line with "//" comments and "/* */" blocks removed; NULL at the end.
    CStringProcessW* ReadLine();
    // 0xB9D530: the next line with something on it.
    CStringProcessW* NextNonEmptyLine();

private:
    // 0xB9D250
    wchar_t* NextLineEnd(wchar_t* psz);

public:
    wchar_t*            m_pszText;          // +00
    wchar_t*            m_pszCursor;        // +04
    int                 m_nSize;            // +08
    int                 m_nRemain;          // +0C characters left
    DWORD               m_dwUnused10;       // +10 never written
    CStringProcessW     m_Line;             // +14
    bool                m_bEnd;             // +28
    bool                m_bInComment;       // +29 inside "/* */"
    int                 m_nLine;            // +2C
    bool                m_bCommentAtStart;  // +30 "//" only before anything else on the line
    BOOL                m_bSingleBreaks;    // +34 a lone CR or LF ends a line, CRLF / LFCR is a tab
    BOOL                m_bSkipBlanks;      // +38 NextNonEmptyLine ignores leading blanks
};

C_ASSERT(FIELD_OFFSET(CStringLineReaderW, m_Line) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(FIELD_OFFSET(CStringLineReaderW, m_bEnd) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CStringLineReaderW, m_bSingleBreaks) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(sizeof(CStringLineReaderW) == (sizeof(void*) == 8 ? 88 : 0x3C));
