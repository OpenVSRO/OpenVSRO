#pragma once

// SkillCoolTimeManager.h: CSkillCoolTimeManager, the skill cool downs of the local player
// ("D:\vss-od\Silkroad\Client\client\SkillCoolTimeManager.cpp", 0x9BAF00..0x9BBC9F).
// CGInterface creates it in its constructor (0x78D050: new 0x14, kept at +0x778, accessor
// 0x778BB0) and calls UpdateCooldowns every frame (0x77B140); the skill slots (CIFSlotWithHelp
// 0x67CFB0) read the rates / remaining times. One list holds the cool downs of single skills
// (dwSkillId) and of cool-down groups (byGroup, shared with the items' groups: 0x778960 /
// 0x77B660 put a group delay into both managers). A skill whose record has a group
// (SSkillRecord::byCoolTimeGroup) is cooled by any running cool down of the same group.
// Dead in the original (no xrefs, not ported): 0x9BB5E0 SetSkillRemainingTime,
// 0x9BB740 GetSkillGraceTime, 0x9BB960 RemoveSkillCooldown.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LList
#include "client/SkillCoolTime.h"

struct SSkillRecord;

// CSkillCoolTimeManager (vftable 0xDE1B84, 1 slot), size 0x14.
class CSkillCoolTimeManager
{
public:
    // 0x9BB080
    CSkillCoolTimeManager();
    // 0x9BAF70 (scalar deleting dtor 0x9BB020): ClearCooldowns, then the list's destructor.
    virtual ~CSkillCoolTimeManager();                                           // 0

    // 0x9BAF00
    void ClearCooldowns();
    // 0x9BB870 (CGInterface 0x77B140, every frame): counts the common cool down and every entry
    // down by g_dwElapsedTime; a run-out entry keeps its tail time, then is erased.
    void UpdateCooldowns();

    // 0x9BB470 (CGInterface 0x778910): the skill's full reuse delay; sets the common cool down.
    void AddSkillCooldown(DWORD dwSkillId);
    // 0x9BB4F0 (packet handler 0x88E090): the skill's reuse delay with nRemainTime left.
    void AddSkillCooldownWithRemaining(DWORD dwSkillId, int nRemainTime);
    // 0x9BB570 (CGInterface 0x778960, 0x77B660): a cool down of the group byGroup.
    void AddGroupCooldown(BYTE byGroup, int nRemainTime, int nTotalTime);

    // 0x9BB620 (GetSkillCooldownRatio): the rate of the first entry of the group, else 0.
    float GetGroupCooldownRatio(BYTE byGroup);
    // 0x9BB670 (GetSkillRemainingTime)
    int GetGroupRemainingTime(BYTE byGroup);
    // 0x9BB6C0 (GetSkillCooldownTailRatio)
    float GetGroupCooldownTailRatio(BYTE byGroup);

    // 0x9BB9C0 (CIFSlotWithHelp 0x67CFB0): the part of the skill's cool down still to run
    // (1 .. 0; 0 when none runs). An entry of the skill itself, or of another skill of its group,
    // else a group entry.
    float GetSkillCooldownRatio(DWORD dwSkillId);
    // 0x9BBA90 (CIFSlotWithHelp 0x67CFB0, 0x81BA10): the milliseconds left, found like the rate.
    int GetSkillRemainingTime(DWORD dwSkillId);
    // 0x9BBB60 (CIFSlotWithHelp 0x67CFB0): the part of the tail time still to run (1 .. 0).
    float GetSkillCooldownTailRatio(DWORD dwSkillId);

private:
    // The entry of the skill, of another skill of its cool-down group or, without a group, of
    // another level of its line (the shared walk of 0x9BB9C0 / 0x9BBA90 / 0x9BBB60, inlined
    // there); end() when none.
    LList<SSkillCoolTime>::Type::iterator FindSkillEntry(const SSkillRecord* pSkill);
    // The first group entry of byGroup (the walk of 0x9BB620 / 0x9BB670 / 0x9BB6C0); end() when
    // none or byGroup is 0.
    LList<SSkillCoolTime>::Type::iterator FindGroupEntry(BYTE byGroup);

public:
    int                             m_nCommonCoolTime;  // +04 ms, Action_CoolTime of the last skill used
    LList<SSkillCoolTime>::Type     m_listCoolTime;     // +08 32-byte nodes
};

C_ASSERT(FIELD_OFFSET(CSkillCoolTimeManager, m_nCommonCoolTime) == 0x04);
C_ASSERT(FIELD_OFFSET(CSkillCoolTimeManager, m_listCoolTime) == 0x08);
C_ASSERT(sizeof(CSkillCoolTimeManager) == 0x14);
