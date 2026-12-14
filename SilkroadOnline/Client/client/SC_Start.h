#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_Start (RTTI .?AVSC_Start@@): the S_Start command of a CGScript:
// `S_Start <save game> [INVISIBLE_PLAYER|INVISIBLE_USER]`: the cut-scene starts: with <save game> the game
// state is kept (SaveGameData of the *player object) and the interface hidden; the flags hide the player
// (the camera target) and / or every other player character and the COS objects.
// Parsed by CGScript::Parse_S_Start (0x520F40),
// run by CGScript::Process_S_Start (0x51AC50). sizeof 0x18.
class SC_Start : public CScriptCommandBase
{
public:
    // 0x503910 (inline); scalar deleting destructor 0x5065B0
    SC_Start()
        : m_dwPlayerObjectId((DWORD)-1)
        , m_bSaveGame(1)
        , m_dwHideFlags(0)
    {
    }

    DWORD m_dwPlayerObjectId;               // +0x0C the *player object (with m_bSaveGame)
    DWORD m_bSaveGame;                      // +0x10
    DWORD m_dwHideFlags;                    // +0x14 CGScript::HIDE_*
};

C_ASSERT(offsetof(SC_Start, m_dwPlayerObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_Start, m_bSaveGame) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_Start, m_dwHideFlags) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(SC_Start) == (sizeof(void*) == 8 ? 40 : 0x18));
