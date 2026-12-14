#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_SubTitle (RTTI .?AVSC_SubTitle@@): the S_SubTitle command of a CGScript:
// `S_SubTitle STITLE_START | STITLE_FINISH <seconds> <height>`: slide the cinema bars in or out.
// Parsed by CGScript::Parse_S_SubTitle (0x50B880),
// run by CGScript::Process_S_SubTitle (0x507190). sizeof 0x18.
class SC_SubTitle : public CScriptCommandBase
{
public:
    // 0x503950 (inline); scalar deleting destructor 0x5065D0
    SC_SubTitle()
        : m_byMode(0)
    {
    }

    DWORD m_dwDurationMs;                   // +0x0C
    int   m_nBarHeight;                     // +0x10
    BYTE  m_byMode;                         // +0x14 SScriptLetterbox::MODE_*
};

C_ASSERT(offsetof(SC_SubTitle, m_dwDurationMs) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_SubTitle, m_nBarHeight) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_SubTitle, m_byMode) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(SC_SubTitle) == (sizeof(void*) == 8 ? 40 : 0x18));
