#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "Client/Script/CScriptCommandBase.h"

// SC_TextBoxAniAdd (RTTI .?AVSC_TextBoxAniAdd@@): the S_TextBoxAniAdd command of a CGScript:
// `<seconds> S_TextBoxAniAdd <id> <interval seconds> <font> <r> <g> <b> "<text>"`: type the text into a
// script text box, one more character every interval (the command queues a copy of itself for the next
// step).
// Parsed by CGScript::Parse_S_TextBoxAniAdd (0x525C90),
// run by CGScript::Process_S_TextBoxAniAdd (0x51BF50). sizeof 0x3C.
class SC_TextBoxAniAdd : public CScriptCommandBase
{
public:
    // 0x50A470 (inline); scalar deleting destructor 0x50C050
    SC_TextBoxAniAdd()
        : m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
    {
    }

    DWORD    m_dwIntervalMs;                // +0x0C
    DWORD    m_dwStartMs;                   // +0x10 the script time of the first step
    int      m_nFont;                       // +0x14
    BYTE     m_byRed;                       // +0x18
    BYTE     m_byGreen;                     // +0x19
    BYTE     m_byBlue;                      // +0x1A
    DWORD    m_dwId;                        // +0x1C
    LWString m_strText;                     // +0x20 expanded (CGScript::ExpandText)
};

C_ASSERT(offsetof(SC_TextBoxAniAdd, m_dwIntervalMs) == 0x0C);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_dwStartMs) == 0x10);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_nFont) == 0x14);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_byRed) == 0x18);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_byGreen) == 0x19);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_byBlue) == 0x1A);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_dwId) == 0x1C);
C_ASSERT(offsetof(SC_TextBoxAniAdd, m_strText) == 0x20);
C_ASSERT(sizeof(SC_TextBoxAniAdd) == 0x3C);
