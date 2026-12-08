#pragma once

// SkillCoolTime.h: SSkillCoolTime, one running cool down of CSkillCoolTimeManager
// (SkillCoolTimeManager.h). No RTTI; struct and member names ours. Built on the stack by the
// Add* members (aggregate stores) and pushed to the manager's list (32-byte nodes).

#include <windows.h>

// The time a cool down stays in the list after it ran out (the slot's "ready" flash), ms.
enum { SKILL_COOLTIME_TAIL_TIME = 500 };

// SSkillCoolTime (0x18)
struct SSkillCoolTime
{
    DWORD   dwSkillId;      // +00 the skill, 0 for a group cool down
    BYTE    byGroup;        // +04 the cool-down group (SSkillRecord::byCoolTimeGroup), 0 for a skill
    BYTE    abyPad05[3];
    int     nTotalTime;     // +08 ms
    int     nRemainTime;    // +0C ms, counted down by CSkillCoolTimeManager::UpdateCooldowns
    int     nTailTime;      // +10 ms, SKILL_COOLTIME_TAIL_TIME, counted down once nRemainTime is 0
    float   fRemainRate;    // +14 nRemainTime / nTotalTime (not below 0)
};

C_ASSERT(FIELD_OFFSET(SSkillCoolTime, nTotalTime) == 0x08);
C_ASSERT(FIELD_OFFSET(SSkillCoolTime, fRemainRate) == 0x14);
C_ASSERT(sizeof(SSkillCoolTime) == 0x18);
