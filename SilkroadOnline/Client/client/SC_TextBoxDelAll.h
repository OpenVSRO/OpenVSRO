#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_TextBoxDelAll (RTTI .?AVSC_TextBoxDelAll@@): the S_TextBoxDelAll command of a CGScript:
// `S_TextBoxDelAll <id>`: clear a script text box.
// Parsed by CGScript::Parse_S_TextBoxDelAll (0x524FF0),
// run by CGScript::Process_S_TextBoxDelAll (0x51BCA0). sizeof 0x10.
class SC_TextBoxDelAll : public CScriptCommandBase
{
public:
    // 0x5042E0 (inline); scalar deleting destructor 0x506EC0
    SC_TextBoxDelAll() {}

    DWORD m_dwId;                           // +0x0C
};

C_ASSERT(offsetof(SC_TextBoxDelAll, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_TextBoxDelAll) == (sizeof(void*) == 8 ? 32 : 0x10));
