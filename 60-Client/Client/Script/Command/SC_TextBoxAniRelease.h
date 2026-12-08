#pragma once

#include <windows.h>
#include <stddef.h>
#include "Client/Script/CScriptCommandBase.h"

// SC_TextBoxAniRelease (RTTI .?AVSC_TextBoxAniRelease@@): the S_TextBoxAniRelease command of a CGScript:
// `S_TextBoxAniRelease <id>`: clear and destroy a typing-animation text box.
// Parsed by CGScript::Parse_S_TextBoxAniRelease (0x525BA0),
// run by CGScript::Process_S_TextBoxAniRelease (0x51BEE0). sizeof 0x10.
class SC_TextBoxAniRelease : public CScriptCommandBase
{
public:
    // 0x504310 (inline); scalar deleting destructor 0x506EE0
    SC_TextBoxAniRelease() {}

    DWORD m_dwId;                           // +0x0C
};

C_ASSERT(offsetof(SC_TextBoxAniRelease, m_dwId) == 0x0C);
C_ASSERT(sizeof(SC_TextBoxAniRelease) == 0x10);
