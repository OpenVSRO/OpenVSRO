#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_End (RTTI .?AVSC_End@@): the S_End command of a CGScript:
// `S_End <keep camera>`: the cut-scene ends (the script stops); 1 (the default) leaves the game camera
// where the script camera was.
// Parsed by CGScript::Parse_S_End (0x50A860),
// run by CGScript::Process_S_End (0x508020). sizeof 0x10.
class SC_End : public CScriptCommandBase
{
public:
    // 0x5038B0 (inline); scalar deleting destructor 0x506570
    SC_End()
        : m_bKeepCamera(1)
    {
    }

    DWORD m_bKeepCamera;                    // +0x0C
};

C_ASSERT(offsetof(SC_End, m_bKeepCamera) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_End) == (sizeof(void*) == 8 ? 32 : 0x10));
