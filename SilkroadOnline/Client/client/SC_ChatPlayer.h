#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_ChatPlayer (RTTI .?AVSC_ChatPlayer@@): the S_ChatPlayer command of a CGScript:
// `S_ChatPlayer <object> <red> <green> <blue> <text in quotes>`: a chat balloon over the character.
// Parsed by CGScript::Parse_S_ChatPlayer (0x521270),
// run by CGScript::Process_S_ChatPlayer (0x51AD30). sizeof 0x30.
class SC_ChatPlayer : public CScriptCommandBase
{
public:
    // 0x50A390 (inline); scalar deleting destructor 0x50BFB0; the object id is not initialised
    SC_ChatPlayer()
        : m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
    {
    }

    BYTE m_byRed;                           // +0x0C
    BYTE m_byGreen;                         // +0x0D
    BYTE m_byBlue;                          // +0x0E
    BYTE byPad0F;                           // +0x0F
    DWORD m_dwObjectId;                     // +0x10
    LWString m_strText;                     // +0x14 CGScript::ExpandText
};

C_ASSERT(offsetof(SC_ChatPlayer, m_byRed) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ChatPlayer, m_byGreen) == (sizeof(void*) == 8 ? 25 : 0x0D));
C_ASSERT(offsetof(SC_ChatPlayer, m_byBlue) == (sizeof(void*) == 8 ? 26 : 0x0E));
C_ASSERT(offsetof(SC_ChatPlayer, m_dwObjectId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ChatPlayer, m_strText) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(SC_ChatPlayer) == (sizeof(void*) == 8 ? 64 : 0x30));
