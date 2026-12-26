#pragma once

#include <windows.h>
#include <map>
#include <string>

// Splits one line of a tab separated reference text into its fields (RTTI CLineParser, vftable
// 0x100A78AC, 1 slot: the deleting destructor 0x10025B50; 0x1C bytes). The line and the field
// are copied into two buffers of 1 MB each; the fields are kept by column index (from 0).
class CLineParser
{
public:
    typedef std::map<int, std::string> FieldMap;

    // 0x10025A20
    CLineParser();
    // 0x10025AA0
    virtual ~CLineParser();

    // 0x10025D90: copies the line that starts at pszSrc, with its CR LF, into m_pLine and points
    // the cursor at it; the length of the line with the CR LF, 0 at the end of the text.
    int ReadLine(const char* pszSrc);
    // 0x10025DE0: every field of the line into m_mapField, by column index.
    void ParseFields();
    // 0x10025F90: empties the fields and drops the cursor.
    void Clear();
    // 0x10025FC0: the next field of the line into m_pField; false when the line is used up.
    bool NextField();
    // 0x10025B40
    FieldMap* GetFields() { return &m_mapField; }

public:
    char*       m_pCursor;      // +4   next field of the line, NULL at the end
    char*       m_pLine;        // +8   1 MB
    char*       m_pField;       // +C   1 MB
    FieldMap    m_mapField;     // +10
};
