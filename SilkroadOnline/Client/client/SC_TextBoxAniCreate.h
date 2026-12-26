#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_TextBoxAniCreate (RTTI .?AVSC_TextBoxAniCreate@@): the S_TextBoxAniCreate command of a CGScript:
// `S_TextBoxAniCreate <id> <x> <y> <width> <height> <rows> <row height> <bottom align> <align>`: the text
// box of an S_TextBoxAniAdd typing animation.
// Parsed by CGScript::Parse_S_TextBoxAniCreate (0x5250E0),
// run by CGScript::Process_S_TextBoxAniCreate (0x51BD00). sizeof 0x28.
class SC_TextBoxAniCreate : public CScriptCommandBase
{
public:
    // 0x503630 (inline); scalar deleting destructor 0x506330
    SC_TextBoxAniCreate()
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
    BYTE  m_bBottomAlign;                   // +0x22
    int   m_nAlign;                         // +0x24 0 left, 1 centre, 2 right
};
