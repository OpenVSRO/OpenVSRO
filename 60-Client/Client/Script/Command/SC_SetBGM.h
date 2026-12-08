#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "Client/Script/CScriptCommandBase.h"

// SC_SetBGM (RTTI .?AVSC_SetBGM@@): the S_SetBGM command of a CGScript:
// `S_SetBGM "<file>" <n>`: the background music (music priority 3; lower case).
// Parsed by CGScript::Parse_S_SetBGM (0x511E20),
// run by CGScript::Process_S_SetBGM (0x509950). sizeof 0x2C.
class SC_SetBGM : public CScriptCommandBase
{
public:
    // 0x50A5E0 (inline); scalar deleting destructor 0x50C140
    SC_SetBGM()
        : m_nUnused(0)
    {
    }

    LWString m_strFile;                     // +0x0C
    int      m_nUnused;                     // +0x28 parsed, not used
};

C_ASSERT(offsetof(SC_SetBGM, m_strFile) == 0x0C);
C_ASSERT(offsetof(SC_SetBGM, m_nUnused) == 0x28);
C_ASSERT(sizeof(SC_SetBGM) == 0x2C);
