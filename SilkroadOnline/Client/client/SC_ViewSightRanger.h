#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ViewSightRanger (RTTI .?AVSC_ViewSightRanger@@): the S_ViewSightRanger command of a CGScript:
// `S_ViewSightRanger <range>`: the world's view range option (SWorld option 8; stored minus one). The
// script keeps the range from before its first change and restores it on destruction.
// Parsed by CGScript::Parse_S_ViewSightRanger (0x50B710),
// run by CGScript::Process_S_ViewSightRanger (0x5044A0). sizeof 0x10.
class SC_ViewSightRanger : public CScriptCommandBase
{
public:
    // 0x503820 (inline); scalar deleting destructor 0x506510
    SC_ViewSightRanger()
        : m_nRange(0)
    {
    }

    short m_nRange;                         // +0x0C
};

C_ASSERT(offsetof(SC_ViewSightRanger, m_nRange) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_ViewSightRanger) == (sizeof(void*) == 8 ? 32 : 0x10));
