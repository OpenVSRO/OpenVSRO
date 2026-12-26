// SPlayerSkillLists.cpp (Client\Skill\SkillStructureByServer.cpp of the original): the learn / withdraw
// changes of the local character's mastery and skill lists (see SPlayerSkillLists.h).
#include "SPlayerSkillLists.h"
#include "BSLib/BSDebug.h"              // BSAssertDialog
#include "CGlobalDataManager.h"         // g_GlobalDataManager
#include "Data/CSkillData.h"

namespace
{
    const char kSPlayerSkillListsSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\Skill\\SkillStructureByServer.cpp";
    const int  ASSERT_LINE_REPLACE_NOT_LEARNED = 319;
    const int  ASSERT_LINE_REMOVE_NOT_LEARNED  = 337;
    const int  ASSERT_LINE_ADD_LEARNED         = 346;

    // A new list entry (operator new 0xC; the level byte 1) of the skill dwSkillId.
    SSkillListEntry* NewSkillEntry(DWORD dwSkillId, CSkillData* pSkill)
    {
        SSkillListEntry* pEntry = new SSkillListEntry;
        pEntry->dwId    = dwSkillId;
        pEntry->byLevel = 1;
        pEntry->pRecord = pSkill;
        return pEntry;
    }

    // The record of a skill entry (its pRecord is the CSkillData).
    SSkillRecord* SkillRecordOf(const SSkillListEntry* pEntry)
    {
        return static_cast<CSkillData*>(pEntry->pRecord)->GetRecord();
    }
}

// 0x9C0B50
bool SPlayerSkillLists::HasMastery(DWORD dwMasteryId)
{
    return masteries.find(dwMasteryId) != masteries.end();
}

// 0x9C0B90
bool SPlayerSkillLists::IsSkillOrHigherKnown(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( skills.find(dwSkillId) != skills.end() )
        return true;
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillRecord* pLearned = SkillRecordOf(it->second);
        if ( pLearned->dwGroupID == pSkill->dwGroupID && pLearned->byBasicLevel >= pSkill->byBasicLevel )
            return true;
    }
    return false;
}

// 0x9C0C80
bool SPlayerSkillLists::HasRequiredMastery(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( skills.find(dwSkillId) != skills.end() )
        return false;
    EntryMap::iterator itMastery = masteries.find(pSkill->adwReqCommonMastery[0]);
    if ( itMastery == masteries.end() )
        return false;
    SSkillListEntry* pMastery = itMastery->second;
    return pMastery && pSkill->abyReqCommonMasteryLevel[0] <= pMastery->byLevel;
}

// 0x9C0D30
bool SPlayerSkillLists::IsSkillWithdrawable(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillRecord* pLearned = SkillRecordOf(it->second);
        for ( int i = 0; i < 3; ++i )
        {
            if ( pLearned->adwReqLearnSkill[i] == pSkill->dwGroupID
              && pLearned->abyReqLearnSkillLevel[i] >= pSkill->byBasicLevel )
                return false;
        }
    }
    return true;
}

// 0x9C0E30
int SPlayerSkillLists::GetWithdrawableLevelCount(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    BYTE byRequiredLevel = 0;
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillRecord* pLearned = SkillRecordOf(it->second);
        for ( int i = 0; i < 3; ++i )
        {
            if ( pLearned->adwReqLearnSkill[i] == pSkill->dwGroupID
              && byRequiredLevel <= pLearned->abyReqLearnSkillLevel[i] )
                byRequiredLevel = pLearned->abyReqLearnSkillLevel[i];
        }
    }
    return pSkill->byBasicLevel - byRequiredLevel;
}

// 0x9C0F40
DWORD SPlayerSkillLists::FindSkillByGroup(DWORD dwGroupId)
{
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        if ( SkillRecordOf(it->second)->dwGroupID == dwGroupId )
            return it->second->dwId;
    }
    return 0;
}

// 0x9C1180
SSkillListEntry* SPlayerSkillLists::FindMastery(DWORD dwMasteryId)
{
    EntryMap::iterator it = masteries.find(dwMasteryId);
    if ( it == masteries.end() )
        return NULL;
    return it->second;
}

// 0x9C1240
void SPlayerSkillLists::RemoveSkill(DWORD dwSkillId)
{
    EntryMap::iterator it = skills.find(dwSkillId);
    if ( it == skills.end() && !BSAssertDialog(ASSERT_LINE_REMOVE_NOT_LEARNED, kSPlayerSkillListsSourceFile, "Not Learned Skill ID, Can't Delete") )
        __debugbreak();
    if ( it != skills.end() )
    {
        delete it->second;
        skills.erase(it);
    }
}

// 0x9C12B0
void SPlayerSkillLists::AddSkill(DWORD dwSkillId)
{
    if ( skills.find(dwSkillId) != skills.end() && !BSAssertDialog(ASSERT_LINE_ADD_LEARNED, kSPlayerSkillListsSourceFile, "Learned Skill ID, Can't Learn") )
        __debugbreak();
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    skills.insert(EntryMap::value_type(dwSkillId, NewSkillEntry(dwSkillId, pSkill)));
}

// 0x9C1370
int SPlayerSkillLists::GetTotalMasteryLevel()
{
    int nTotal = 0;
    for ( EntryMap::iterator it = masteries.begin(); it != masteries.end(); ++it )
        nTotal += it->second->byLevel;
    return nTotal;
}

// 0x9C13D0
bool SPlayerSkillLists::IsMasteryWithdrawable(DWORD dwMasteryId)
{
    SSkillListEntry* pMastery = FindMastery(dwMasteryId);
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillRecord* pLearned = SkillRecordOf(it->second);
        for ( int i = 0; i < 2; ++i )
        {
            if ( pLearned->adwReqCommonMastery[i] == dwMasteryId
              && pLearned->abyReqCommonMasteryLevel[i] >= pMastery->byLevel )
                return false;
        }
    }
    return true;
}

// 0x9C14D0
int SPlayerSkillLists::GetWithdrawableMasteryLevelCount(DWORD dwMasteryId)
{
    SSkillListEntry* pMastery = FindMastery(dwMasteryId);
    BYTE byRequiredLevel = 0;
    for ( EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillRecord* pLearned = SkillRecordOf(it->second);
        for ( int i = 0; i < 2; ++i )
        {
            if ( pLearned->adwReqCommonMastery[i] == dwMasteryId
              && byRequiredLevel <= pLearned->abyReqCommonMasteryLevel[i] )
                byRequiredLevel = pLearned->abyReqCommonMasteryLevel[i];
        }
    }
    return pMastery->byLevel - byRequiredLevel;
}

// 0x9C15D0
void SPlayerSkillLists::LearnSkill(DWORD dwSkillId)
{
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( pSkill->GetRecord()->byBasicLevel != 1 )
    {
        // The previous level of the line (one level lower) is replaced.
        CSkillData::LevelList* pPrevious = pSkill->GetPreviousLevels();
        for ( CSkillData::LevelList::iterator it = pPrevious->begin(); it != pPrevious->end(); ++it )
        {
            SSkillRecord* pPrev = (*it)->GetRecord();
            if ( pSkill->GetRecord()->dwGroupID == pPrev->dwGroupID
                 && pSkill->GetRecord()->byBasicLevel == pPrev->byBasicLevel + 1 )
            {
                RemoveSkill(pPrev->dwID);
                break;
            }
        }
    }
    skills.insert(EntryMap::value_type(dwSkillId, NewSkillEntry(dwSkillId, pSkill)));
}

// 0x9C1750
void SPlayerSkillLists::ReplaceSkill(DWORD dwLearnedSkillId, DWORD dwNewSkillId)
{
    EntryMap::iterator it = skills.find(dwLearnedSkillId);
    if ( it == skills.end() && !BSAssertDialog(ASSERT_LINE_REPLACE_NOT_LEARNED, kSPlayerSkillListsSourceFile, "Not Learned Skill ID, Can't Delete") )
        __debugbreak();
    if ( it != skills.end() )
    {
        delete it->second;
        skills.erase(it);
    }
    if ( dwNewSkillId )
        AddSkill(dwNewSkillId);
}
