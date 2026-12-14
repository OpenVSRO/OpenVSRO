#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_CameraSetState (RTTI .?AVSC_CameraSetState@@): the S_CameraSetState command of a CGScript:
// `S_CameraSetState <custom>`: 1: the script camera stops following its target (CGScript::m_bCustomCamera).
// Parsed by CGScript::Parse_S_CameraSetState (0x50B600),
// run by CGScript::Process_S_CameraSetState (0x504480). sizeof 0x10.
class SC_CameraSetState : public CScriptCommandBase
{
public:
    // 0x503850 (inline); scalar deleting destructor 0x506530
    SC_CameraSetState()
        : m_bCustomCamera(0)
    {
    }

    BYTE m_bCustomCamera;                   // +0x0C
};

C_ASSERT(offsetof(SC_CameraSetState, m_bCustomCamera) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_CameraSetState) == (sizeof(void*) == 8 ? 32 : 0x10));
