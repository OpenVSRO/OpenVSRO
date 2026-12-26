#pragma once

#include "CLineParser.h"

// Reads a reference text line by line, each line split into its fields by column (RTTI
// CRefDataParser2, vftable 0x100A78B4, 1 slot: the deleting destructor 0x10025CB0; 0x2C bytes).
// The text tables (TextDataName.txt...) are read with it.
class CRefDataParser2
{
public:
    // 0x10025BC0
    CRefDataParser2();
    // 0x10025C30
    virtual ~CRefDataParser2();

    // 0x10025FE0
    bool Open(const char* pszFile);
    // 0x10026000: frees the text (the pointer is kept).
    void Close();
    // 0x10026010: the fields of the next line, NULL at the end of the text.
    CLineParser::FieldMap* ReadLine();
    // 0x10026040
    void ClearFields();

public:
    CLineParser m_LineParser;   // +4
    char*       m_pBuffer;      // +20  the text (RefText_LoadFile)
    char*       m_pCursor;      // +24  next line
    char*       m_pWork;        // +28  1 MB, not used
};
