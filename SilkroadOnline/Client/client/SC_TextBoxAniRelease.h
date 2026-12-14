#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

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

C_ASSERT(offsetof(SC_TextBoxAniRelease, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_TextBoxAniRelease) == (sizeof(void*) == 8 ? 32 : 0x10));
