#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include <d3dx9math.h>             // D3DXVECTOR3
#include "Client/Script/CScriptCommandBase.h"

// SC_ObjectMoveTo (RTTI .?AVSC_ObjectMoveTo@@): the S_ObjectMoveTo command of a CGScript:
// `S_ObjectMoveTo <object> <region x> <region z> <x> <y> <z>`: walk the character to the position.
// Parsed by CGScript::Parse_S_ObjectMoveTo (0x522370),
// run by CGScript::Process_S_ObjectMoveTo (0x51B0E0). sizeof 0x3C.
class SC_ObjectMoveTo : public CScriptCommandBase
{
public:
    // 0x50A400 (inline); scalar deleting destructor 0x50C000
    SC_ObjectMoveTo()
        : m_byRegionX(0)
        , m_byRegionZ(0)
        , m_vPosition(0.0f, 0.0f, 0.0f)
    {
    }

    DWORD       m_dwObjectId;               // +0x0C
    LWString    m_strUnused;                // +0x10 never set
    BYTE        m_byRegionX;                // +0x2C the destination region: x sector
    BYTE        m_byRegionZ;                // +0x2D and z sector
    D3DXVECTOR3 m_vPosition;                // +0x30
};

C_ASSERT(offsetof(SC_ObjectMoveTo, m_dwObjectId) == 0x0C);
C_ASSERT(offsetof(SC_ObjectMoveTo, m_strUnused) == 0x10);
C_ASSERT(offsetof(SC_ObjectMoveTo, m_byRegionX) == 0x2C);
C_ASSERT(offsetof(SC_ObjectMoveTo, m_byRegionZ) == 0x2D);
C_ASSERT(offsetof(SC_ObjectMoveTo, m_vPosition) == 0x30);
C_ASSERT(sizeof(SC_ObjectMoveTo) == 0x3C);
