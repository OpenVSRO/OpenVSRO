#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_DecoSkillTarget (RTTI .?AVSC_DecoSkillTarget@@): the S_DecoSkillTarget command of a CGScript:
// `S_DecoSkillTarget <deco> <source> <target> <skill code name> <fire seconds>`: the effect of the skill from
// the source at the target (a skill deco); with a fire time an S_DecoSkillTargetFire is queued then (a
// ready - wait - shot skill only).
// Parsed by CGScript::Parse_S_DecoSkillTarget (0x527DA0),
// run by CGScript::Process_S_DecoSkillTarget (0x51F050). sizeof 0x20.
class SC_DecoSkillTarget : public CScriptCommandBase
{
public:
    // 0x503A20 (inline); scalar deleting destructor 0x5066B0; only the fire delay is initialised
    SC_DecoSkillTarget()
        : m_dwFireDelayMs(0)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C the deco (CGScript::m_mapDecoSkills)
    DWORD m_dwSourceId;                     // +0x10
    DWORD m_dwTargetId;                     // +0x14
    DWORD m_dwSkillId;                      // +0x18
    DWORD m_dwFireDelayMs;                  // +0x1C
};

C_ASSERT(offsetof(SC_DecoSkillTarget, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_DecoSkillTarget, m_dwSourceId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_DecoSkillTarget, m_dwTargetId) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_DecoSkillTarget, m_dwSkillId) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_DecoSkillTarget, m_dwFireDelayMs) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(sizeof(SC_DecoSkillTarget) == (sizeof(void*) == 8 ? 48 : 0x20));
