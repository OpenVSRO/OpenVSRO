#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CScriptCommandBase.h"

// SC_Teleport (RTTI .?AVSC_Teleport@@): the S_Teleport command of a CGScript:
// `S_Teleport <object> <region x> <region z> <x> <y> <z> <angle>`: the character jumps there (its region
// and the neighbours are loaded).
// Parsed by CGScript::Parse_S_Teleport (0x526150),
// run by CGScript::Process_S_Teleport (0x51C1F0). sizeof 0x24.
class SC_Teleport : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x5064B0; the object id is not initialised
    SC_Teleport()
        : m_wRegionId(0)
        , m_vPosition(0.0f, 0.0f, 0.0f)
        , m_fAngle(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    WORD m_wRegionId;                       // +0x10
    WORD wPad12;                            // +0x12
    D3DXVECTOR3 m_vPosition;                // +0x14
    float m_fAngle;                         // +0x20 radians (the script gives degrees)
};

C_ASSERT(offsetof(SC_Teleport, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_Teleport, m_wRegionId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_Teleport, m_vPosition) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_Teleport, m_fAngle) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(sizeof(SC_Teleport) == (sizeof(void*) == 8 ? 48 : 0x24));
