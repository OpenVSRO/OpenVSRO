#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "CScriptCommandBase.h"

// SC_ObjectAniToName (RTTI .?AVSC_ObjectAniToName@@): the S_ObjectAniToName command of a CGScript:
// `S_ObjectAniToName <object> <mix> <blend> "<animation>"`: play an animation file on the character.
// Parsed by CGScript::Parse_S_ObjectAniToName (0x526FD0),
// run by CGScript::Process_S_ObjectAniToName (0x51EEA0). sizeof 0x34.
class SC_ObjectAniToName : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x50C0A0
    SC_ObjectAniToName()
        : m_bMix(1)
        , m_fBlend(1.0f)
    {
    }

    DWORD    m_dwObjectId;                  // +0x0C
    LWString m_strAnimation;                // +0x10 the animation file, lower case (CGScript::LoadAnimation)
    BYTE     m_bMix;                        // +0x2C 0 ("*SCR_ANI_NOBLEND"): the running animations stop first
    float    m_fBlend;                      // +0x30
};

C_ASSERT(offsetof(SC_ObjectAniToName, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectAniToName, m_strAnimation) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_ObjectAniToName, m_bMix) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_ObjectAniToName, m_fBlend) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(sizeof(SC_ObjectAniToName) == (sizeof(void*) == 8 ? 72 : 0x34));
