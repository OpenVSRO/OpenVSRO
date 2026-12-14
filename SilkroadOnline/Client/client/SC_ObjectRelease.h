#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectRelease (RTTI .?AVSC_ObjectRelease@@): the S_ObjectRelease command of a CGScript:
// `S_ObjectRelease <object>`: remove the script character <object>.
// Parsed by CGScript::Parse_S_ObjectRelease (0x522280),
// run by CGScript::Process_S_ObjectRelease (0x51B0A0). sizeof 0x10.
class SC_ObjectRelease : public CScriptCommandBase
{
public:
    // 0x5041F0 (inline); scalar deleting destructor 0x506E20
    SC_ObjectRelease() {}

    DWORD m_dwObjectId;                     // +0x0C the script character (CGScript::ResolveObjectName)
};

C_ASSERT(offsetof(SC_ObjectRelease, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_ObjectRelease) == (sizeof(void*) == 8 ? 32 : 0x10));
