#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_TextBoxCreate (RTTI .?AVSC_TextBoxCreate@@): the S_TextBoxCreate command of a CGScript:
// `S_TextBoxCreate <id> <x> <y> <width> <height> <rows> <row height> <bottom align> <align>`: a CIFTextBox
// window of the script at the 800 x 600 position.
// Parsed by CGScript::Parse_S_TextBoxCreate (0x524030),
// run by CGScript::Process_S_TextBoxCreate (0x51B880). sizeof 0x2C.
class SC_TextBoxCreate : public CScriptCommandBase
{
public:
    // 0x5036F0 (inline); scalar deleting destructor 0x506390
    SC_TextBoxCreate()
        : m_byRows(0)
        , m_byRowHeight(0)
        , m_bBottomAlign(0)
    {
    }

    DWORD m_dwId;                           // +0x0C the window id (CGScript::RegisterObjectName)
    int   m_nX;                             // +0x10 on the screen
    int   m_nY;                             // +0x14
    int   m_nWidth;                         // +0x18
    int   m_nHeight;                        // +0x1C
    BYTE  m_byRows;                         // +0x20 the lines kept and shown
    BYTE  m_byRowHeight;                    // +0x21
    int   m_nAlign;                         // +0x24 0 left, 1 centre, 2 right
    BYTE  m_bBottomAlign;                   // +0x28
};

C_ASSERT(offsetof(SC_TextBoxCreate, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_TextBoxCreate, m_nX) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_TextBoxCreate, m_nY) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_TextBoxCreate, m_nWidth) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_TextBoxCreate, m_nHeight) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SC_TextBoxCreate, m_byRows) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(SC_TextBoxCreate, m_byRowHeight) == (sizeof(void*) == 8 ? 45 : 0x21));
C_ASSERT(offsetof(SC_TextBoxCreate, m_nAlign) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SC_TextBoxCreate, m_bBottomAlign) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(sizeof(SC_TextBoxCreate) == (sizeof(void*) == 8 ? 56 : 0x2C));
