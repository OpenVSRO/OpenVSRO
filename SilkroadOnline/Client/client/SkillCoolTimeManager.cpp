#include "client/SkillCoolTimeManager.h"

#include "BSLib/BSDebug.h"                  // BS_ASSERT_DIALOG
#include "gfx/gfxmainframe/FrameTime.h"     // g_dwElapsedTime
#include "client/CGlobalDataManager.h"      // g_GlobalDataManager
#include "client/Data/CSkillData.h"         // SSkillRecord

// 0x9BB080
CSkillCoolTimeManager::CSkillCoolTimeManager()
    : m_nCommonCoolTime(0)
{
}

// 0x9BAF70
CSkillCoolTimeManager::~CSkillCoolTimeManager()
{
    ClearCooldowns();
}

// 0x9BAF00
void CSkillCoolTimeManager::ClearCooldowns()
{
    m_listCoolTime.clear();
}

// 0x9BB870. The elapsed time is read once. As in CItemReuseDelayManager::Update, the
// original divides by zero for an entry with a total time of 0 and time left (x87 default masks:
// +inf rate). Not in the original (fix): its rate is 0.
void CSkillCoolTimeManager::UpdateCooldowns()
{
    int nElapsed = (int)g_dwElapsedTime;

    m_nCommonCoolTime -= nElapsed;
    if (m_nCommonCoolTime < 0)
        m_nCommonCoolTime = 0;

    for (LList<SSkillCoolTime>::Type::iterator it = m_listCoolTime.begin(); it != m_listCoolTime.end(); )
    {
        if (it->nRemainTime > 0)
        {
            int nRemain = it->nRemainTime - nElapsed;
            it->nRemainTime = (nRemain <= 0) ? 0 : nRemain;
            float fRate = it->nTotalTime ? (float)it->nRemainTime / it->nTotalTime : 0.0f;   // Not in the original (fix): no division by a total time of 0
            if (fRate <= 0.0f)
                fRate = 0.0f;
            it->fRemainRate = fRate;
            ++it;
        }
        else if (it->nTailTime > 0)
        {
            int nTail = it->nTailTime - nElapsed;
            it->nTailTime = (nTail <= 0) ? 0 : nTail;
            ++it;
        }
        else
        {
            it = m_listCoolTime.erase(it);
        }
    }
}

// 0x9BB470.
void CSkillCoolTimeManager::AddSkillCooldown(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    SSkillCoolTime coolTime = { dwSkillId, 0, { 0, 0, 0 }, pSkill->nActionReuseDelay,
                                pSkill->nActionReuseDelay, SKILL_COOLTIME_TAIL_TIME, 0.0f };
    m_listCoolTime.push_back(coolTime);
    m_nCommonCoolTime = pSkill->nActionCoolTime;
}

// 0x9BB4F0. Also sets the common cool down from the record (the full Action_CoolTime).
void CSkillCoolTimeManager::AddSkillCooldownWithRemaining(DWORD dwSkillId, int nRemainTime)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    SSkillCoolTime coolTime = { dwSkillId, 0, { 0, 0, 0 }, pSkill->nActionReuseDelay,
                                nRemainTime, SKILL_COOLTIME_TAIL_TIME, 0.0f };
    m_listCoolTime.push_back(coolTime);
    m_nCommonCoolTime = pSkill->nActionCoolTime;
}

// 0x9BB570
void CSkillCoolTimeManager::AddGroupCooldown(BYTE byGroup, int nRemainTime, int nTotalTime)
{
    SSkillCoolTime coolTime = { 0, byGroup, { 0, 0, 0 }, nTotalTime, nRemainTime,
                                SKILL_COOLTIME_TAIL_TIME, 0.0f };
    m_listCoolTime.push_back(coolTime);
}

LList<SSkillCoolTime>::Type::iterator CSkillCoolTimeManager::FindGroupEntry(BYTE byGroup)
{
    LList<SSkillCoolTime>::Type::iterator it = m_listCoolTime.begin();
    for ( ; it != m_listCoolTime.end(); ++it)
    {
        if (byGroup && it->byGroup == byGroup)
            break;
    }
    return it;
}

// 0x9BB620
float CSkillCoolTimeManager::GetGroupCooldownRatio(BYTE byGroup)
{
    LList<SSkillCoolTime>::Type::iterator it = FindGroupEntry(byGroup);
    return (it != m_listCoolTime.end()) ? it->fRemainRate : 0.0f;
}

// 0x9BB670
int CSkillCoolTimeManager::GetGroupRemainingTime(BYTE byGroup)
{
    LList<SSkillCoolTime>::Type::iterator it = FindGroupEntry(byGroup);
    return (it != m_listCoolTime.end()) ? it->nRemainTime : 0;
}

// 0x9BB6C0
float CSkillCoolTimeManager::GetGroupCooldownTailRatio(BYTE byGroup)
{
    LList<SSkillCoolTime>::Type::iterator it = FindGroupEntry(byGroup);
    if (it == m_listCoolTime.end())
        return 0.0f;
    float fRate = (float)it->nTailTime / (float)SKILL_COOLTIME_TAIL_TIME;
    return (fRate <= 0.0f) ? 0.0f : fRate;
}

// Not in the original (fix): a skill without a cool-down group is also cooled by another level of
// its line, as on the server; a level change made it ready. The other parts of a chain (not
// learnable) keep their own cool down.
LList<SSkillCoolTime>::Type::iterator CSkillCoolTimeManager::FindSkillEntry(const SSkillRecord* pSkill)
{
    BYTE byGroup = pSkill->byCoolTimeGroup;
    LList<SSkillCoolTime>::Type::iterator it = m_listCoolTime.begin();
    for ( ; it != m_listCoolTime.end(); ++it)
    {
        if (it->dwSkillId == pSkill->dwID)
            break;
        if (it->dwSkillId && (byGroup || pSkill->dwReqLearnSP))
        {
            SSkillRecord* pOther = g_GlobalDataManager.GetSkillData(it->dwSkillId);
            if (pOther && pOther->byCoolTimeGroup == byGroup
                && (byGroup || (pOther->dwReqLearnSP && pOther->dwGroupID == pSkill->dwGroupID)))
                break;
        }
    }
    return it;
}

// 0x9BB9C0
float CSkillCoolTimeManager::GetSkillCooldownRatio(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    BS_ASSERT_DIALOG(pSkill);
    BYTE byGroup = pSkill->byCoolTimeGroup;
    LList<SSkillCoolTime>::Type::iterator it = FindSkillEntry(pSkill);
    if (it != m_listCoolTime.end())
        return it->fRemainRate;
    return GetGroupCooldownRatio(byGroup);
}

// 0x9BBA90
int CSkillCoolTimeManager::GetSkillRemainingTime(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    BS_ASSERT_DIALOG(pSkill);
    BYTE byGroup = pSkill->byCoolTimeGroup;
    LList<SSkillCoolTime>::Type::iterator it = FindSkillEntry(pSkill);
    if (it != m_listCoolTime.end())
        return it->nRemainTime;
    return GetGroupRemainingTime(byGroup);
}

// 0x9BBB60
float CSkillCoolTimeManager::GetSkillCooldownTailRatio(DWORD dwSkillId)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    BS_ASSERT_DIALOG(pSkill);
    BYTE byGroup = pSkill->byCoolTimeGroup;
    LList<SSkillCoolTime>::Type::iterator it = FindSkillEntry(pSkill);
    if (it == m_listCoolTime.end())
        return GetGroupCooldownTailRatio(byGroup);
    float fRate = (float)it->nTailTime / (float)SKILL_COOLTIME_TAIL_TIME;
    return (fRate <= 0.0f) ? 0.0f : fRate;
}
