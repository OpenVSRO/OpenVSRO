#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CScriptCommandBase.h"

// SC_CameraTeleport (RTTI .?AVSC_CameraTeleport@@): the S_CameraTeleport command of a CGScript:
// `S_CameraTeleport <region x> <region z> <x> <y> <z> <pitch> <yaw> <roll> <distance>`: the script
// camera jumps there (the world's origin region moves to the region).
// Parsed by CGScript::Parse_S_CameraTeleport (0x50B1A0),
// run by CGScript::Process_S_CameraTeleport (0x507000). sizeof 0x2C.
class SC_CameraTeleport : public CScriptCommandBase
{
public:
    // 0x506250 (inline); scalar deleting destructor 0x5062F0; everything 0
    SC_CameraTeleport()
        : m_wRegionId(0)
    {
        m_afTrack[0] = m_afTrack[1] = m_afTrack[2] = m_afTrack[3] = 0.0f;
        m_vLookAt = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }

    WORD m_wRegionId;                       // +0x0C x sector in the low byte, z sector in the high byte
    WORD wPad0E;                            // +0x0E
    float m_afTrack[4];                     // +0x10 pitch, yaw, roll, distance
    D3DXVECTOR3 m_vLookAt;                  // +0x20
};

C_ASSERT(offsetof(SC_CameraTeleport, m_wRegionId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_CameraTeleport, m_afTrack) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_CameraTeleport, m_vLookAt) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(sizeof(SC_CameraTeleport) == (sizeof(void*) == 8 ? 56 : 0x2C));
