#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "CScriptCommandBase.h"

// SC_SoundPlay (RTTI .?AVSC_SoundPlay@@): the S_SoundPlay command of a CGScript:
// `S_SoundPlay "<file>"`: play a sound file once (lower case).
// Parsed by CGScript::Parse_S_SoundPlay (0x511BF0),
// run by CGScript::Process_S_SoundPlay (0x5098C0). sizeof 0x28.
class SC_SoundPlay : public CScriptCommandBase
{
public:
    // 0x50AD30 (inline); scalar deleting destructor 0x50C260
    SC_SoundPlay() {}

    LWString m_strFile;                     // +0x0C
};

C_ASSERT(offsetof(SC_SoundPlay, m_strFile) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_SoundPlay) == (sizeof(void*) == 8 ? 56 : 0x28));
