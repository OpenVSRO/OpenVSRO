#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_DecoEftAdd (RTTI .?AVSC_DecoEftAdd@@): the S_DecoEftAdd command of a CGScript:
// `S_DecoEftAdd <object> <x> <y> <z> <option> <value> <seconds> <effect in quotes>`: a palette effect on the
// model of the character (ICompoundObj::ConfigurePaletteModifier) on the part the line names (Bip01 or
// cloak01 .. cloak04, up to the next quote).
// Parsed by CGScript::Parse_S_DecoEftAdd (0x522D40),
// run by CGScript::Process_S_DecoEftAdd (0x51B4A0). sizeof 0x60.
class SC_DecoEftAdd : public CScriptCommandBase
{
public:
    // inline (destructor emission 0x50A2B0); scalar deleting destructor 0x50BF40; the object id is not initialised
    SC_DecoEftAdd()
        : m_vOffset(0.0f, 0.0f, 0.0f)
        , m_dwDurationMs(0)
        , m_bOption(0)
        , m_fValue(0.0f)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    LWString m_strEffect;                   // +0x10 lower case
    LWString m_strPart;                     // +0x2C the model part (empty: none)
    D3DXVECTOR3 m_vOffset;                  // +0x48
    DWORD m_dwDurationMs;                   // +0x54
    BYTE m_bOption;                         // +0x58
    BYTE abyPad59[3];                       // +0x59
    float m_fValue;                         // +0x5C
};

C_ASSERT(offsetof(SC_DecoEftAdd, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_DecoEftAdd, m_strEffect) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_DecoEftAdd, m_strPart) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_DecoEftAdd, m_vOffset) == (sizeof(void*) == 8 ? 96 : 0x48));
C_ASSERT(offsetof(SC_DecoEftAdd, m_dwDurationMs) == (sizeof(void*) == 8 ? 108 : 0x54));
C_ASSERT(offsetof(SC_DecoEftAdd, m_bOption) == (sizeof(void*) == 8 ? 112 : 0x58));
C_ASSERT(offsetof(SC_DecoEftAdd, m_fValue) == (sizeof(void*) == 8 ? 116 : 0x5C));
C_ASSERT(sizeof(SC_DecoEftAdd) == (sizeof(void*) == 8 ? 120 : 0x60));
