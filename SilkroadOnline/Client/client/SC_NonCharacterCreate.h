#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_NonCharacterCreate (RTTI .?AVSC_NonCharacterCreate@@): the S_NonCharacterCreate command of a CGScript:
// `S_NonCharacterCreate <object> <region x> <region z> <x> <y> <z> <angle> <scale> <model in quotes>`: a
// script object (CICScriptObj) of the model file, on character data of its own.
// Parsed by CGScript::Parse_S_NonCharacterCreate (0x5279F0),
// run by CGScript::Process_S_NonCharacterCreate (0x5164B0). sizeof 0x44.
class SC_NonCharacterCreate : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x50C0F0; everything 0
    SC_NonCharacterCreate()
        : m_dwObjectId(0)
        , m_wRegionId(0)
        , m_vPosition(0.0f, 0.0f, 0.0f)
        , m_fAngle(0.0f)
        , m_fScale(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    LWString m_strModel;                    // +0x10 lower case
    WORD m_wRegionId;                       // +0x2C
    WORD wPad2E;                            // +0x2E
    D3DXVECTOR3 m_vPosition;                // +0x30
    float m_fAngle;                         // +0x3C degrees
    float m_fScale;                         // +0x40
};

C_ASSERT(offsetof(SC_NonCharacterCreate, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_NonCharacterCreate, m_strModel) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_NonCharacterCreate, m_wRegionId) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_NonCharacterCreate, m_vPosition) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(SC_NonCharacterCreate, m_fAngle) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(SC_NonCharacterCreate, m_fScale) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(sizeof(SC_NonCharacterCreate) == (sizeof(void*) == 8 ? 88 : 0x44));
