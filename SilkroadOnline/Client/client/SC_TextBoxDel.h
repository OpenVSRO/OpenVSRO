#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_TextBoxDel (RTTI .?AVSC_TextBoxDel@@): the S_TextBoxDel command of a CGScript:
// `S_TextBoxDel <id> <line>`: delete one line of a script text box (an empty line is appended).
// Parsed by CGScript::Parse_S_TextBoxDel (0x524EC0),
// run by CGScript::Process_S_TextBoxDel (0x51BBB0). sizeof 0x14.
class SC_TextBoxDel : public CScriptCommandBase
{
public:
    // 0x503670 (inline); scalar deleting destructor 0x506350
    SC_TextBoxDel() {}

    DWORD m_dwId;                           // +0x0C
    int   m_nLine;                          // +0x10
};

C_ASSERT(offsetof(SC_TextBoxDel, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_TextBoxDel, m_nLine) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(sizeof(SC_TextBoxDel) == (sizeof(void*) == 8 ? 32 : 0x14));
