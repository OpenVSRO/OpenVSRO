#pragma once

#include <windows.h>
#include <stddef.h>
#include "Client/Script/CScriptCommandBase.h"

// SC_TextBoxRelease (RTTI .?AVSC_TextBoxRelease@@): the S_TextBoxRelease command of a CGScript:
// `S_TextBoxRelease <id>`: clear and destroy a script text box.
// Parsed by CGScript::Parse_S_TextBoxRelease (0x524DD0),
// run by CGScript::Process_S_TextBoxRelease (0x51BB40). sizeof 0x10.
class SC_TextBoxRelease : public CScriptCommandBase
{
public:
    // 0x5042B0 (inline); scalar deleting destructor 0x506EA0
    SC_TextBoxRelease() {}

    DWORD m_dwId;                           // +0x0C
};

C_ASSERT(offsetof(SC_TextBoxRelease, m_dwId) == 0x0C);
C_ASSERT(sizeof(SC_TextBoxRelease) == 0x10);
