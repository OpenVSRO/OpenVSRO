#pragma once

#include <windows.h>

// Text helpers of the reference readers (in the framework part of the DLL).
//
// 0x10040290: reads the whole UTF-16 file (its first code unit, the byte order mark, is skipped)
// and returns it in the ANSI code page in a new[] buffer; NULL when the file cannot be opened or
// the text is empty.
char* RefText_LoadFile(const char* pszFile);
// 0x100404A0: copies the field at pszSrc (up to a tab or a CR LF) into pszDst and returns the
// start of the next field, NULL at the end of the text.
char* RefText_NextField(char* pszSrc, char* pszDst);

// Reads a reference text field by field (RTTI CRefDataParser, vftable 0x100A78BC, 1 slot: the
// deleting destructor 0x10026070; 0x10 bytes). The Ref* records read their row with it.
class CRefDataParser
{
public:
    // 0x10026050 (m_pCursor is not set)
    CRefDataParser();
    // 0x10026090
    virtual ~CRefDataParser();

    // 0x100260C0
    bool Open(const char* pszFile);
    // 0x100260E0: frees the text (the pointer is kept).
    void Close();
    // 0x100260F0: the next field into m_pField.
    bool NextField();
    // 0x10026110: the next field, "" when there is none (bFound false).
    const char* ReadString(bool& bFound);
    // 0x10026130: atol of the next field, 0 when there is none.
    long ReadLong(bool& bFound);
    // 0x10026160: atof of the next field, 0 when there is none.
    float ReadFloat(bool& bFound);

    bool IsValid() const { return m_pCursor != NULL; }

public:
    char*   m_pBuffer;      // +4   the text (RefText_LoadFile)
    char*   m_pCursor;      // +8   next field, NULL at the end
    char*   m_pField;       // +C   1 MB
};

C_ASSERT(FIELD_OFFSET(CRefDataParser, m_pCursor) == 0x8);
C_ASSERT(sizeof(CRefDataParser) == 0x10);
