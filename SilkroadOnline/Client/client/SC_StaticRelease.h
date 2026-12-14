#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_StaticRelease (RTTI .?AVSC_StaticRelease@@): the S_StaticRelease command of a CGScript:
// `S_StaticRelease <id>`: destroy a text label.
// Parsed by CGScript::Parse_S_StaticRelease (0x523F40),
// run by CGScript::Process_S_StaticRelease (0x51B810). sizeof 0x10.
class SC_StaticRelease : public CScriptCommandBase
{
public:
    // 0x504280 (inline); scalar deleting destructor 0x506E80
    SC_StaticRelease() {}

    DWORD m_dwId;                           // +0x0C
};

C_ASSERT(offsetof(SC_StaticRelease, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_StaticRelease) == (sizeof(void*) == 8 ? 32 : 0x10));
