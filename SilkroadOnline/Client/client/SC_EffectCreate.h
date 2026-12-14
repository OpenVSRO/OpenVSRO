#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_EffectCreate (RTTI .?AVSC_EffectCreate@@): the S_EffectCreate command of a CGScript:
// `S_EffectCreate <object> <effect in quotes> <region x> <region z> <x> <y> <z> <angle> <scale> <play>`: an
// effect object (CIDecoStopObj) at the place, kept in CGScript::m_mapStopEffects.
// Parsed by CGScript::Parse_S_EffectCreate (0x522850),
// run by CGScript::Process_S_EffectCreate (0x5163A0). sizeof 0x48.
class SC_EffectCreate : public CScriptCommandBase
{
public:
    // inline; scalar deleting destructor 0x50BF60; the object id is not initialised
    SC_EffectCreate()
        : m_wRegionId(0)
        , m_vPosition(0.0f, 0.0f, 0.0f)
        , m_bPlay(0)
        , m_fAngle(0.0f)
        , m_fScale(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    LWString m_strEffect;                   // +0x10 lower case
    WORD m_wRegionId;                       // +0x2C
    WORD wPad2E;                            // +0x2E
    D3DXVECTOR3 m_vPosition;                // +0x30
    BYTE m_bPlay;                           // +0x3C
    BYTE abyPad3D[3];                       // +0x3D
    float m_fAngle;                         // +0x40 degrees
    float m_fScale;                         // +0x44
};

C_ASSERT(offsetof(SC_EffectCreate, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_EffectCreate, m_strEffect) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_EffectCreate, m_wRegionId) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_EffectCreate, m_vPosition) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(SC_EffectCreate, m_bPlay) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(SC_EffectCreate, m_fAngle) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(offsetof(SC_EffectCreate, m_fScale) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(sizeof(SC_EffectCreate) == (sizeof(void*) == 8 ? 96 : 0x48));
