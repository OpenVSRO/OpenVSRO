#pragma once

#include <windows.h>
#include <stddef.h>
#include "Client/Script/CScriptCommandBase.h"

// SC_ObjectTurn (RTTI .?AVSC_ObjectTurn@@): the S_ObjectTurn command of a CGScript:
// `S_ObjectTurn <object> <degrees> <with player>`: turn the character (with 1 the local player's display
// character too) to the heading.
// Parsed by CGScript::Parse_S_ObjectTurn (0x5225A0),
// run by CGScript::Process_S_ObjectTurn (0x51B330). sizeof 0x18.
class SC_ObjectTurn : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x5064D0
    SC_ObjectTurn()
        : m_fDegrees(0.0f)
        , m_bWithPlayer(0)
    {
    }

    float m_fDegrees;                       // +0x0C
    BYTE  m_bWithPlayer;                    // +0x10
    DWORD m_dwObjectId;                     // +0x14
};

C_ASSERT(offsetof(SC_ObjectTurn, m_fDegrees) == 0x0C);
C_ASSERT(offsetof(SC_ObjectTurn, m_bWithPlayer) == 0x10);
C_ASSERT(offsetof(SC_ObjectTurn, m_dwObjectId) == 0x14);
C_ASSERT(sizeof(SC_ObjectTurn) == 0x18);
