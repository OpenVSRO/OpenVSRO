#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_DecoSkillTargetFire (RTTI .?AVSC_DecoSkillTargetFire@@): the S_DecoSkillTargetFire command of a CGScript:
// the shot of an S_DecoSkillTarget (no script token): the deco runs its final effect group.
// Queued by CGScript::Process_S_DecoSkillTarget (no parse handler),
// run by CGScript::Process_S_DecoSkillTargetFire (0x51C2A0). sizeof 0x10.
class SC_DecoSkillTargetFire : public CScriptCommandBase
{
public:
    // 0x5044F0 (inline); scalar deleting destructor 0x5071D0; the object id is not initialised
    SC_DecoSkillTargetFire() {}

    DWORD m_dwObjectId;                     // +0x0C
};

C_ASSERT(offsetof(SC_DecoSkillTargetFire, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_DecoSkillTargetFire) == (sizeof(void*) == 8 ? 32 : 0x10));
