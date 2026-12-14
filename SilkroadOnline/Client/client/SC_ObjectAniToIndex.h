#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectAniToIndex (RTTI .?AVSC_ObjectAniToIndex@@): the S_ObjectAniToIndex command of a CGScript:
// `S_ObjectAniToIndex <object> <mix> <blend> *<ANI_name>`: play a default animation of the character.
// Parsed by CGScript::Parse_S_ObjectAniToIndex (0x5274D0),
// run by CGScript::Process_S_ObjectAniToIndex (0x51B1F0). sizeof 0x1C.
class SC_ObjectAniToIndex : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x506690
    SC_ObjectAniToIndex()
        : m_dwObjectId(0)
        , m_bMix(1)
        , m_fBlend(1.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    DWORD m_dwAnimation;                    // +0x10 the animation index (CICScriptObjManager::GetAnimationID)
    BYTE  m_bMix;                           // +0x14 0 ("*SCR_ANI_NOBLEND"): the running animations stop first
    float m_fBlend;                         // +0x18
};

C_ASSERT(offsetof(SC_ObjectAniToIndex, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectAniToIndex, m_dwAnimation) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectAniToIndex, m_bMix) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_ObjectAniToIndex, m_fBlend) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(sizeof(SC_ObjectAniToIndex) == (sizeof(void*) == 8 ? 40 : 0x1C));
