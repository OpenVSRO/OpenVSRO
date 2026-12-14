#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectMotionState (RTTI .?AVSC_ObjectMotionState@@): the S_ObjectMotionState command of a CGScript:
// `S_ObjectMotionState <object> <state>`: the character's motion mode (state 0: mode 0, 1..3: modes 2..4).
// Parsed by CGScript::Parse_S_ObjectMotionState (0x522720),
// run by CGScript::Process_S_ObjectMotionState (0x51B410). sizeof 0x14.
class SC_ObjectMotionState : public CScriptCommandBase
{
public:
    // 0x503760 (inline); scalar deleting destructor 0x5063D0
    SC_ObjectMotionState()
        : m_byState(0)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    BYTE  m_byState;                        // +0x10
};

C_ASSERT(offsetof(SC_ObjectMotionState, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectMotionState, m_byState) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(sizeof(SC_ObjectMotionState) == (sizeof(void*) == 8 ? 32 : 0x14));
