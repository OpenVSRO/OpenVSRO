#pragma once

#include <windows.h>
#include <stddef.h>
#include "Client/Script/CScriptCommandBase.h"

// SC_TextBoxAniDelAll (RTTI .?AVSC_TextBoxAniDelAll@@): the S_TextBoxAniDelAll command of a CGScript:
// `S_TextBoxAniDelAll <id>`: clear a typing-animation text box.
// Parsed by CGScript::Parse_S_TextBoxAniDelAll (0x526060),
// run by CGScript::Process_S_TextBoxAniDelAll (0x51C190). sizeof 0x10.
class SC_TextBoxAniDelAll : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x506F00
    SC_TextBoxAniDelAll() {}

    DWORD m_dwId;                           // +0x0C
};

C_ASSERT(offsetof(SC_TextBoxAniDelAll, m_dwId) == 0x0C);
C_ASSERT(sizeof(SC_TextBoxAniDelAll) == 0x10);
