#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "SSkillListEntry.h"

// SPlayerSkillLists: the local character's mastery and skill lists, a member of the skill window
// (CIFSkill::m_skillLists, +0x36C). Filled by CICPlayer::ReadSkillLists (0x9D92B0; the inserts
// 0x9D8390 / 0x9C0980 are std::map inserts), emptied by Clear 0x6A98E0; the learn / withdraw packets
// change them through the members below (source Client\Skill\SkillStructureByServer.cpp, 0x9C0B50 ..
// 0x9C1750). sizeof 0x18 (the two maps; CIFSkill's next member sits at +0x384). The skill entries'
// pRecord is the CSkillData of the skill, the mastery entries' the CMasteryData.
struct SPlayerSkillLists
{
    typedef LMap<DWORD, SSkillListEntry*>::Type EntryMap;

    // 0x6AA880: both maps empty.
    SPlayerSkillLists() {}
    // 0x6AA7D0: Clear, then the maps.
    ~SPlayerSkillLists() { Clear(); }

    // 0x9C0B50: the mastery dwMasteryId is in the list.
    bool HasMastery(DWORD dwMasteryId);
    // 0x9C0B90: the skill dwSkillId, or a level of its line at least as high, is learned.
    bool IsSkillOrHigherKnown(DWORD dwSkillId);
    // 0x9C0C80: the skill dwSkillId is not learned yet and the first mastery it requires is learned at
    // the required level (the skill window shows its icon instead of the disabled one).
    bool HasRequiredMastery(DWORD dwSkillId);
    // 0x9C0D30: no learned skill requires the skill dwSkillId's line at its level or above
    // (ReqLearn_Skill1..3), so the level can be withdrawn.
    bool IsSkillWithdrawable(DWORD dwSkillId);
    // 0x9C0E30: how many levels of the learned skill dwSkillId can be withdrawn: its level minus the
    // highest level of its line another learned skill requires (ReqLearn_Skill1..3).
    int GetWithdrawableLevelCount(DWORD dwSkillId);
    // 0x9C0F40: the learned skill of the skill line dwGroupId; 0 when none.
    DWORD FindSkillByGroup(DWORD dwGroupId);
    // 0x9C1180: the mastery dwMasteryId; NULL when it is not there.
    SSkillListEntry* FindMastery(DWORD dwMasteryId);
    // 0x9C1240: the learned skill dwSkillId leaves the list and its entry is freed (asserts it is there).
    void RemoveSkill(DWORD dwSkillId);
    // 0x9C12B0: the skill dwSkillId joins the list (asserts it is not there yet).
    void AddSkill(DWORD dwSkillId);
    // 0x9C1370: the sum of the mastery levels.
    int GetTotalMasteryLevel();
    // 0x9C13D0: no learned skill requires the mastery dwMasteryId at its level or above
    // (ReqCommon_Mastery1 / 2), so a level can be withdrawn.
    bool IsMasteryWithdrawable(DWORD dwMasteryId);
    // 0x9C14D0: how many levels of the mastery dwMasteryId can be withdrawn: its level minus the
    // highest level of it a learned skill requires.
    int GetWithdrawableMasteryLevelCount(DWORD dwMasteryId);
    // 0x9C15D0: a learned skill: a level above 1 replaces the previous level of its line.
    void LearnSkill(DWORD dwSkillId);
    // 0x9C1750: a withdrawn skill level: the learned dwLearnedSkillId leaves the list (asserts it is
    // there; its entry is freed); a non-zero dwNewSkillId (the level below) joins it.
    void ReplaceSkill(DWORD dwLearnedSkillId, DWORD dwNewSkillId);

    // 0x6A98E0 (index ClearSkillData; called by CICPlayer and the skill window): free every entry
    // (operator new / free pairs) and empty both maps.
    void Clear()
    {
        for (EntryMap::iterator it = masteries.begin(); it != masteries.end(); ++it)
            delete it->second;
        for (EntryMap::iterator it = skills.begin(); it != skills.end(); ++it)
            delete it->second;
        masteries.clear();
        skills.clear();
    }

    EntryMap masteries;     // +0x00 mastery id -> entry
    EntryMap skills;        // +0x0C skill id -> entry
};
C_ASSERT(offsetof(SPlayerSkillLists, skills) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SPlayerSkillLists) == (sizeof(void*) == 8 ? 32 : 0x18));
