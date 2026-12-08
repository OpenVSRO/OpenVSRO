#pragma once

#include <windows.h>
#include <stddef.h>
#include "Client/Script/CScriptCommandBase.h"

// SC_DecoEftClear (RTTI .?AVSC_DecoEftClear@@): the S_DecoEftClear command of a CGScript:
// `S_DecoEftClear <object>`: drop the palette effects of the model of the character.
// Parsed by CGScript::Parse_S_DecoEftClear (0x5231F0),
// run by CGScript::Process_S_DecoEftClear (0x51B5A0). sizeof 0x10.
class SC_DecoEftClear : public CScriptCommandBase
{
public:
    // 0x504250 (inline); scalar deleting destructor 0x506E60; the object id is not initialised
    SC_DecoEftClear() {}

    DWORD m_dwObjectId;                     // +0x0C
};

C_ASSERT(offsetof(SC_DecoEftClear, m_dwObjectId) == 0x0C);
C_ASSERT(sizeof(SC_DecoEftClear) == 0x10);
