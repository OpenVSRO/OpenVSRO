#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CScriptCommandBase.h"

// SC_ObjectCreate (RTTI .?AVSC_ObjectCreate@@): the S_ObjectCreate command of a CGScript:
// `S_ObjectCreate <object> <character code name> <region x> <region z> <x> <y> <z> <angle> <scale>`: a
// script character (CGScript::SetupScriptCharacterView).
// Parsed by CGScript::Parse_S_ObjectCreate (0x526B70),
// run by CGScript::Process_S_ObjectCreate (0x51ADA0). sizeof 0x2C.
class SC_ObjectCreate : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x506650; everything 0
    SC_ObjectCreate()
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

C_ASSERT(offsetof(SC_ObjectCreate, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectCreate, m_dwRefObjId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectCreate, m_wRegionId) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_ObjectCreate, m_vPosition) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_ObjectCreate, m_fAngle) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SC_ObjectCreate, m_fScale) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(sizeof(SC_ObjectCreate) == (sizeof(void*) == 8 ? 56 : 0x2C));
