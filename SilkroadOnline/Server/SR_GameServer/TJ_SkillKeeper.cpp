#include "SR_GameServer/TJ_SkillKeeper.h"


#include "SR_GameServer/AsyncQuery.h"              // AQ_BrutalQuery
#include "SR_GameServer/GObjPC.h"

#include <strsafe.h>
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/SkillData.h"           // Skill::sSkillActor, sSkillActorData
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*

namespace
{

// ---------------------------------------------------------------------------------------------
// CTJ_SkillKeeper (chunk 8)

inline ITimedJobCommonData* RecordOf(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

// sub_404CA0 (asserts) + sub_46C1F0 on the skill map +0x888 of the reference data: NULL for an
// unknown ID.
const RefSkill* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        GetSingleton_CGameReferenceData()->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : it->second;
}

// A new parameter block of the job's action (sub_5A9AE0 and the stores of vf12).
Skill::sSkillActorData* NewSkillParams(const RefSkill* pSkill)
{
    Skill::sSkillActorData* pParams = Skill::sSkillActorData::New();
    pParams->dwHPCost = 0;
    pParams->dwMPCost = 0;
    pParams->byHwanCost = 0;
    pParams->pSkill = pSkill;
    pParams->byResultFlags = 0;
    return pParams;
}

// The statement of the record every 300 seconds of the job (AQ_BrutalQuery::Post of slot 1).
void SaveEvery300(CTJ_SkillKeeper* pJob)
{
    if (pJob->m_f0C < 300.0)
        return;
    pJob->m_f0C = (float)(pJob->m_f0C - 300.0);
    std::string strQuery;
    pJob->BuildSaveQuery(&strQuery);
    AQ_BrutalQuery::Post(strQuery.c_str());
}

}  // namespace

// The pool of the skill keepers (LINKGAP pass; its dynamic initializer 0x657000 sits in the
// range of TJ_CharParamKeeper.cpp): no init function, 500 per block, the name from its SetName
// instance 0x658D50.
CChunkAllocatorST<CTJ_SkillKeeper> g_TJSkillKeeperPool(NULL, 0, 500,
    "CTJ_SkillKeeper");                                             // 0xD15A58, initializer 0x657000

// 0x6500C0
#pragma warning(push)
#pragma warning(disable: 4355)  // the member trigger keeps a pointer to its job
CTJ_SkillKeeper::CTJ_SkillKeeper()
    : m_Trigger(this)
{
    m_Trigger.m_pfnTrigger = &CTJ_SkillKeeper::OnTrigger;
    m_fTick = 0.0f;
    m_bActive = 1;
    m_bStopRequested = 0;
}
#pragma warning(pop)

// CTJ_SkillKeeper::vf01 (0x6514A0)
INT_PTR CTJ_SkillKeeper::BuildSaveQuery(std::string* pstrQuery)
{
    INT_PTR nResult = GetRecordID();
    if (!nResult)
        return nResult;
    if (m_bActive)
        return CTimedJob::BuildSaveQuery(pstrQuery);
    char szQuery[0xC00];
    szQuery[0] = 0;
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d",
                         GetRecordID()))
    {
        BSAssertFail();
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return (INT_PTR)pstrQuery;
}

// CTJ_SkillKeeper::vf08 (0x6511D0): the whole seconds of the tick (64-bit truncation) leave it;
// the stop of an ended job (m_bActive 0 without a stop request) ends the buff of the job's
// skill and reports event 111 to the peer.
int CTJ_SkillKeeper::Update(float fElapsed)
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    if (pRecord->GetCategory() == 0 && pRecord->GetData1() == DEVIL_SPIRIT_JOB && !GetRecordID())
        return TRUE; // Wait for the insert callback to assign the record ID.
    m_f0C = fElapsed + m_f0C;
    m_fTick = fElapsed + m_fTick;
    if (m_fTick > 1.0)
    {
        DWORD dwSeconds = (DWORD)(__int64)m_fTick;
        if (pRecord->GetData2() == 1)
        {
            DWORD dwNow = (DWORD)time(NULL);
            bool keepEquipped = true;
            if (pRecord->GetCategory() == 0 && pRecord->GetData1() == DEVIL_SPIRIT_JOB)
            {
                CGItem* pSpirit = static_cast<CGObjChar*>(m_pOwner)->FindEquippedDevilSpirit(
                    static_cast<DWORD>(pRecord->GetJobID()));
                keepEquipped = pSpirit && pSpirit->GetID64() == pRecord->GetSerial64();
            }
            if (!keepEquipped || (DWORD)pRecord->GetTimeToKeep() <= dwNow)
            {
                m_bActive = 0;
                m_f0C = 0.0f;
                m_fTick = 0.0f;
            }
            else
            {
                m_fTick = (float)(m_fTick - (double)dwSeconds);
                SaveEvery300(this);
            }
        }
        else if (pRecord->GetData2())
        {
            BSAssertFail();
        }
        else if ((DWORD)pRecord->GetTimeToKeep() <= dwSeconds)
        {
            pRecord->SetTimeToKeep(0);
            m_f0C = 0.0f;
            m_bActive = 0;
            m_fTick = 0.0f;
        }
        else
        {
            pRecord->SetTimeToKeep(pRecord->GetTimeToKeep() - dwSeconds);
            m_fTick = (float)(m_fTick - (double)dwSeconds);
            SaveEvery300(this);
        }
    }
    if (!m_bActive && !m_bStopRequested)
    {
        CGObjChar* pOwner = (CGObjChar*)m_pOwner;
        Skill::sSkillActor* pBuff =
            pOwner->m_SkillBlock.FindBuff((DWORD)pRecord->GetJobID(), 0);
        if (pBuff && pBuff->pTargetBlock->pTrigger == &m_Trigger)
        {
            // The manager frees the job before the skill block processes End().
            pBuff->pTargetBlock->pTrigger = NULL;
            pBuff->End(1);
        }
        // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
        m_pPeer->LogItem(111, 0, 0, 0, RecordOf(this)->GetJobID(), NULL, (CGItem*)m_pRecord,
                         NULL);
    }
    return m_bActive;
}

// CTJ_SkillKeeper::vf09 (0x650D20)
void CTJ_SkillKeeper::Clear()
{
    CTimedJob::Clear();
    m_fTick = 0.0f;
    m_bStopRequested = 0;
}

// CTJ_SkillKeeper::vf10 (0x650CE0).
void __stdcall CTJ_SkillKeeper::ReturnToPool()
{
    Clear();
    g_TJSkillKeeperPool.Free(this);
}

// CTJ_SkillKeeper::vf12 (0x650E70): the target block's +0x18 is the duration in ms and +0x1C the
// job's trigger; the action (state 0x3000, kind 2) joins the owner's buffs, the cast is announced
// (0xB070 kind 1, 0xB071 kind 1) and gets a second parameter block (the first goes back to its
// pool) whose action ID (+0x0C, as the pool left it) goes out with 0x3206 {8 and the COS game ID
// / 0, action ID, duration}; then the overlaps are set and the skill is engaged.
bool CTJ_SkillKeeper::IsDevilSpiritBuff(const RefSkill* skill)
{
    if (!skill || skill->Param[0] != 3 || skill->Target_Required
        || skill->ParamValueAt(SKILLPTR_efr2))
        return false;
    const DWORD* duration = skill->ParamValueAt(SKILLPTR_dura);
    if (!duration || *duration < 1000)
        return false;
    const DWORD* const* requirements = skill->ParamSlotsAt(SKILLPTR_reqi);
    for (int i = 0; i < 5 && requirements[i]; ++i)
    {
        if (requirements[i][0] == 14 && requirements[i][1] == 1)
            return true;
    }
    return skill->TargetGroup_Self != 0 && !skill->TargetGroup_Ally
        && !skill->TargetGroup_Party && !skill->TargetGroup_Enemy_M
        && !skill->TargetGroup_Enemy_P && !skill->TargetGroup_Neutral && !skill->TargetGroup_DontCare;
}

BOOL CTJ_SkillKeeper::Start()
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_fTick = 0.0f;
    const RefSkill* pSkill = FindRefSkill((DWORD)pRecord->GetJobID());
    const DWORD* pDuration = pSkill ? pSkill->ParamValueAt(SKILLPTR_dura) : NULL;
    CGObjChar* pOwner = static_cast<CGObjChar*>(m_pOwner);
    if (pRecord->GetCategory() == 0 && pRecord->GetData1() == DEVIL_SPIRIT_JOB)
    {
        CGItem* pItem = pOwner->FindEquippedDevilSpirit(static_cast<DWORD>(pRecord->GetJobID()));
        if (!IsDevilSpiritBuff(pSkill) || !pItem
            || pItem->GetID64() != pRecord->GetSerial64()
            || pOwner->m_SkillBlock.HasOverlap(pSkill->Action_Overlap))
        {
            m_bActive = 0;
            m_bStopRequested = 1;
            return TRUE;
        }
    }
    __int64 nSeconds = pRecord->GetTimeToKeep();
    if (pRecord->GetData2() == 1)
        nSeconds -= (__int64)time(NULL);
    if (nSeconds <= 0 || !pDuration || !*pDuration)
    {
        m_bActive = 0;
        m_bStopRequested = 1;
        return TRUE;
    }
    Skill::sSkillPreEngageData* pTargets = Skill::sSkillPreEngageData::New();
    Skill::sSkillActorData* pParams = Skill::sSkillActorData::New();
    Skill::sSkillActor* pAction = Skill::sSkillActor::New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->dwMainTargetID = 0;
    pBlock->dwTargetID = 0;
    pBlock->byFlag = 12;
    DWORD* pdwDuration = &pTargets->dwDuration;
    const __int64 nMilliseconds = 1000 * nSeconds;
    const bool bLongPremium = pSkill->Basic_Code == "SKILL_MALL_PRE_APRU_4W_01";
    const DWORD dwCap = bLongPremium ? MAXDWORD : *pDuration;
    *pdwDuration = nMilliseconds > dwCap ? dwCap : (DWORD)nMilliseconds;
    pBlock->dwSkillID = (DWORD)pRecord->GetJobID();
    pTargets->pTrigger = &m_Trigger;
    pAction->pTargetBlock = pTargets;
    pAction->pData = pParams;
    pParams->dwHPCost = 0;
    pParams->dwMPCost = 0;
    pParams->byHwanCost = 0;
    pParams->pSkill = pSkill;
    pParams->byResultFlags = 0;
    pAction->wCastState = 0x3000;
    pAction->dwStartTick = GetTickCount();
    pAction->dwStage = 2;
    CGCharSkillBlock& block = pOwner->m_SkillBlock;
    block.AddAction(pAction);
    block.SendCastStart(pAction->pData, pAction->wCastState,
                        pAction->pTargetBlock);
    block.SendResult(1, 0, pAction->pData->dwActionID, 0);
    Skill::sSkillActorData* pNewParams = NewSkillParams(pSkill);
    Skill::sSkillActorData::Delete(&pAction->pData);
    pAction->pData = pNewParams;

    pAction->dwStartTick = GetTickCount();
    if (pSkill->Action_Overlap)
        block.SetOverlapBits((DWORD)pSkill->Action_Overlap, 0);
    const DWORD* pOvl2 = pSkill->ParamValueAt(SKILLPTR_ovl2);
    if (pOvl2)
        block.SetOverlapBits(*pOvl2, 0);
    EngageSkill(pOwner, pAction);
    m_bActive = 1;
    // Publish a timed buff only after its effects and equipment requirements are applied.
    if (!pAction->dwActive)
        return TRUE;

    block.SendBuffData(pNewParams, pSkill);
    CMsg* pMsg = m_pPeer->AllocMsg(0x3206);
    if (pMsg)
    {
        BYTE byKind;
        if (GObj_Cast(pOwner)->IsPet())
        {
            DWORD dwGameID = GObj_Cast(pOwner)->GetGameID();
            byKind = 8;
            pMsg->WriteBytes(&byKind, 1);
            pMsg->WriteBytes(&dwGameID, 4);
        }
        else
        {
            byKind = 0;
            pMsg->WriteBytes(&byKind, 1);
        }
        pMsg->WriteBytes(&pAction->pData->dwActionID, 4);
        pMsg->WriteBytes(pdwDuration, 4);
        m_pPeer->SendMsg(pMsg);
    }
    return TRUE;
}

// sub_651480
int CTJ_SkillKeeper::OnTrigger(DWORD_PTR dwKind, DWORD_PTR dwArg)
{
    if (dwKind == 1)
    {
        m_bActive = 0;
        m_bStopRequested = 1;
    }
    return 0;
}

// sub_650D40
BOOL CTJ_SkillKeeper::CanEngage(DWORD dwSkillID, CGObjChar* pChar)
{
    Skill::sSkillPreEngageData* pTargets = Skill::sSkillPreEngageData::New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->byFlag = 0;
    pBlock->dwMainTargetID = 0;
    pBlock->dwTargetID = 0;
    pBlock->dwSkillID = dwSkillID;
    // An unknown skill ID is refused like a skill without 'dura' (the original reads it through
    // NULL).
    const RefSkill* pSkill = FindRefSkill(dwSkillID);
    const DWORD* pDura = pSkill ? pSkill->ParamValueAt(SKILLPTR_dura) : NULL;
    WORD wError;
    if (pDura)
    {
        if (pTargets->dwDuration > *pDura)
        {
            BSAssertFail();
            pTargets->dwDuration = *pSkill->ParamValueAt(SKILLPTR_dura);
        }
        wError = CheckSkillPreEngageCondition_2(pChar, pTargets, 255, NULL);
    }
    else
    {
        BSAssertFail();
        wError = 0x3003;
    }
    Skill::sSkillPreEngageData::Delete(&pTargets);
    if (wError)
    {
        if (GObj_Cast(pChar)->IsCOS())
        {
            CGObjChar* pOwner = ((CGObjCOS*)pChar)->m_pOwner;
            if (pOwner)
            {
                CMsg* pMsg = pOwner->AllocMsgForPeer(0xB070);
                BYTE byKind = 2;
                pMsg->WriteBytes(&byKind, 1);
                pMsg->WriteBytes(&wError, 2);
                pOwner->SendMsgToPeer(pMsg);
                return wError == 0;
            }
        }
        else
        {
            pChar->m_SkillBlock.SendError(wError);
        }
    }
    return wError == 0;
}


