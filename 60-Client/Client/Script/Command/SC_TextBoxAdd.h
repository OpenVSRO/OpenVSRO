#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "Client/Script/CScriptCommandBase.h"

// SC_TextBoxAdd (RTTI .?AVSC_TextBoxAdd@@): the S_TextBoxAdd command of a CGScript:
// `S_TextBoxAdd <id> <font> <r> <g> <b> "<text>"`: append a line to a script text box.
// Parsed by CGScript::Parse_S_TextBoxAdd (0x524AF0),
// run by CGScript::Process_S_TextBoxAdd (0x51BA60). sizeof 0x30.
class SC_TextBoxAdd : public CScriptCommandBase
{
public:
    // 0x50A0F0 (inline); scalar deleting destructor 0x50BE50
    SC_TextBoxAdd()
        : m_byFont(0)
        , m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
    {
    }

    DWORD    m_dwId;                        // +0x0C
    LWString m_strText;                     // +0x10 expanded (CGScript::ExpandText)
    BYTE     m_byFont;                      // +0x2C
    BYTE     m_byRed;                       // +0x2D
    BYTE     m_byGreen;                     // +0x2E
    BYTE     m_byBlue;                      // +0x2F
};

C_ASSERT(offsetof(SC_TextBoxAdd, m_dwId) == 0x0C);
C_ASSERT(offsetof(SC_TextBoxAdd, m_strText) == 0x10);
C_ASSERT(offsetof(SC_TextBoxAdd, m_byFont) == 0x2C);
C_ASSERT(offsetof(SC_TextBoxAdd, m_byRed) == 0x2D);
C_ASSERT(offsetof(SC_TextBoxAdd, m_byGreen) == 0x2E);
C_ASSERT(offsetof(SC_TextBoxAdd, m_byBlue) == 0x2F);
C_ASSERT(sizeof(SC_TextBoxAdd) == 0x30);
