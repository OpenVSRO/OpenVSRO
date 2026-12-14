#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_SetWorldTime (RTTI .?AVSC_SetWorldTime@@): the S_SetWorldTime command of a CGScript:
// `S_SetWorldTime <hour>`: the world's time of day.
// Parsed by CGScript::Parse_S_SetWorldTime (0x50A750),
// run by CGScript::Process_S_SetWorldTime (0x5041B0). sizeof 0x10.
class SC_SetWorldTime : public CScriptCommandBase
{
public:
    // 0x5038E0 (inline); scalar deleting destructor 0x506590
    SC_SetWorldTime()
        : m_byHour(0)
    {
    }

    BYTE m_byHour;                          // +0x0C 0 .. 23
};

C_ASSERT(offsetof(SC_SetWorldTime, m_byHour) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_SetWorldTime) == (sizeof(void*) == 8 ? 32 : 0x10));
