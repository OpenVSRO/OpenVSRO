#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_EffectRelease (RTTI .?AVSC_EffectRelease@@): the S_EffectRelease command of a CGScript:
// `S_EffectRelease <object>`: stop the effect object and forget it.
// Parsed by CGScript::Parse_S_EffectRelease (0x522C50),
// run by CGScript::Process_S_EffectRelease (0x51EFD0). sizeof 0x10.
class SC_EffectRelease : public CScriptCommandBase
{
public:
    // 0x504220 (inline); scalar deleting destructor 0x506E40; the object id is not initialised
    SC_EffectRelease() {}

    DWORD m_dwObjectId;                     // +0x0C
};

C_ASSERT(offsetof(SC_EffectRelease, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_EffectRelease) == (sizeof(void*) == 8 ? 32 : 0x10));
