#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CScriptCommandBase.h"

// SC_CameraInsert (RTTI .?AVSC_CameraInsert@@): the S_CameraInsert command of a CGScript:
// `S_CameraInsert <time> <region x> <region z> <x> <y> <z> <pitch> <yaw> <roll> <distance>`: a key
// of the camera scenario (CCameraScenario::AddEntry).
// Parsed by CGScript::Parse_S_CameraInsert (0x50AEA0),
// run by CGScript::Process_S_CameraInsert (0x504440). sizeof 0x30.
class SC_CameraInsert : public CScriptCommandBase
{
public:
    // inline only (no constructor emission of its own); everything 0
    SC_CameraInsert()
        : m_wRegionId(0)
        , m_fTime(0.0f)
    {
        m_afTrack[0] = m_afTrack[1] = m_afTrack[2] = m_afTrack[3] = 0.0f;
        m_vPosition = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }

    WORD m_wRegionId;                       // +0x0C x sector in the low byte, z sector in the high byte
    WORD wPad0E;                            // +0x0E
    float m_afTrack[4];                     // +0x10 pitch, yaw, roll, distance
    D3DXVECTOR3 m_vPosition;                // +0x20 the look-at point
    float m_fTime;                          // +0x2C the key's scenario time (s)
};

C_ASSERT(offsetof(SC_CameraInsert, m_wRegionId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_CameraInsert, m_afTrack) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_CameraInsert, m_vPosition) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(SC_CameraInsert, m_fTime) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(sizeof(SC_CameraInsert) == (sizeof(void*) == 8 ? 64 : 0x30));
