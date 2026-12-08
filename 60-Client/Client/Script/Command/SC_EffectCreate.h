#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LWString
#include "Client/Script/CScriptCommandBase.h"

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

C_ASSERT(offsetof(SC_EffectCreate, m_dwObjectId) == 0x0C);
C_ASSERT(offsetof(SC_EffectCreate, m_strEffect) == 0x10);
C_ASSERT(offsetof(SC_EffectCreate, m_wRegionId) == 0x2C);
C_ASSERT(offsetof(SC_EffectCreate, m_vPosition) == 0x30);
C_ASSERT(offsetof(SC_EffectCreate, m_bPlay) == 0x3C);
C_ASSERT(offsetof(SC_EffectCreate, m_fAngle) == 0x40);
C_ASSERT(offsetof(SC_EffectCreate, m_fScale) == 0x44);
C_ASSERT(sizeof(SC_EffectCreate) == 0x48);
