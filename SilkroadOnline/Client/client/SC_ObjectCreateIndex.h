#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CScriptCommandBase.h"

// SC_ObjectCreateIndex (RTTI .?AVSC_ObjectCreateIndex@@): the S_ObjectCreateIndex command of a CGScript:
// `S_ObjectCreateIndex <object> <index> <region x> <region z> <x> <y> <z> <angle> <scale>`: as S_ObjectCreate,
// the character picked from the 52 player-character models by index (0 past the end).
// Parsed by CGScript::Parse_S_ObjectCreateIndex (0x521810),
// run by CGScript::Process_S_ObjectCreateIndex (0x51AF60). sizeof 0x2C.
class SC_ObjectCreateIndex : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x506430; everything 0
    SC_ObjectCreateIndex()
        : m_dwObjectId(0)
        , m_dwRefObjId(0)
        , m_wRegionId(0)
        , m_vPosition(0.0f, 0.0f, 0.0f)
        , m_fAngle(0.0f)
        , m_fScale(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    DWORD m_dwRefObjId;                     // +0x10 the ref object id of the character
    WORD m_wRegionId;                       // +0x14 x sector in the low byte, z sector in the high byte
    WORD wPad16;                            // +0x16
    D3DXVECTOR3 m_vPosition;                // +0x18
    float m_fAngle;                         // +0x24 degrees
    float m_fScale;                         // +0x28
};

C_ASSERT(offsetof(SC_ObjectCreateIndex, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectCreateIndex, m_dwRefObjId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectCreateIndex, m_wRegionId) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_ObjectCreateIndex, m_vPosition) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_ObjectCreateIndex, m_fAngle) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SC_ObjectCreateIndex, m_fScale) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(sizeof(SC_ObjectCreateIndex) == (sizeof(void*) == 8 ? 56 : 0x2C));
