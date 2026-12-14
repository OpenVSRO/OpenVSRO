#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectOptionSet (RTTI .?AVSC_ObjectOptionSet@@): the S_ObjectOptionSet command of a CGScript:
// `S_ObjectOptionSet <object> <*SCR_OBJ_option> [speed]`: a display / movement option of the character.
// Parsed by CGScript::Parse_S_ObjectOptionSet (0x521520),
// run by CGScript::Process_S_ObjectOptionSet (0x51AE40). sizeof 0x18.
class SC_ObjectOptionSet : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x506450
    SC_ObjectOptionSet()
        : m_nOption(0)
        , m_fSpeed(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    int   m_nOption;                        // +0x10 OPTION_*
    float m_fSpeed;                         // +0x14 OPTION_WALKSPEED / OPTION_RUNSPEED
};

C_ASSERT(offsetof(SC_ObjectOptionSet, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectOptionSet, m_nOption) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectOptionSet, m_fSpeed) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(SC_ObjectOptionSet) == (sizeof(void*) == 8 ? 40 : 0x18));
