#include "TJ_PenaltyKeeper.h"
#include "SR_GameServer/Item/UsedItemLimit.h"         // CCompositeItemWork

#include <string>

#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"              // AQ_BrutalQuery
#include "SR_GameServer/Object/GObjPC.h"

#include "TJ_PremiumKeeper.h"
#include "TJ_CoolTimeKeeper.h"
#include "TJ_CompositeItemKeeper.h"
#include "TJ_CharParamKeeper.h"
#include <string.h>
#include <time.h>
#include <strsafe.h>
#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"             // CDBTable::FreeRecord
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "ServerCommon/RefData/RefRecords.h"
#include "ServerCommon/RefData/RefDataObj.h"            // RefObjItem::CoolTimeID
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerCommon/RefData/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "NavMesh_New/RegionManagerBody.h"      // IRegionManager::ResolveMove (slot 12)
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/Object/GObjCOS.h"
#include "SR_GameServer/Skill/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/Skill/SkillData.h"
#include "SR_GameServer/Skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*
#include "BSNet/IBSNet.h"
#include "ClientNet/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/Trigger/TriggeredActor.h"
#include <algorithm>
#include <list>
#include <map>
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/Item/GItemEquip.h"          // CGObjPC::IsInFreeBattleTeam
#include "SR_GameServer/Item/GItemMonsterCapsule.h" // GameReferenceData_FindSkillByCodeName
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/GameWorld/Region.h"              // CRegion
#include "SR_GameServer/Object/GObjStruct.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "SR_GameServer/Shop/FleaMarket.h"              // CGObj::SendToRegion
#include "SR_GameServer/Object/GObjRelationMgr.h"
#include "SR_ShardManager/PackedDateTime.h"   // PackedDateTime_GetLocal (game server copy)
#include <stdlib.h>
#include "SR_GameServer/Object/GObjFactory.h"
#include "SR_GameServer/Object/GObjPoolT.h"
#include "SR_GameServer/Game.h"                // CGame::FindPCByJID
#include "SR_GameServer/AsyncQuery/AsyncJobMgr.h"         // AJ_POINT_RECORD::Get48
#include "SR_GameServer/GameExtern.h"          // GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameWorld/PublicInstance.h"      // CPublicInstanceWorldMgr
#include "SR_GameServer/Event/EventArg.h"            // CGameWorldMgr::FindWorld, CGameWorldLayer
#include "SR_GameServer/AI/GameAI.h"              // CGameAI::FindForRef
#include "SR_GameServer/GameWorld/GameWorld.h"           // CGameWorld::GetLayer
#include "SR_GameServer/Object/GObjChar.h"            // DBTable_ReleaseRecord
#include "SR_GameServer/Transaction.h"         // GetSingleton_CLogBuilder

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
const CSkillData* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : reinterpret_cast<const CSkillData*>(it->second);
}

// A new parameter block of the job's action (sub_5A9AE0 and the stores of vf12).
BYTE* NewSkillParams(const CSkillData* pSkill)
{
    BYTE* pParams = SkillParamBlock_New();
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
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

// CCompositeItemWork::vf05 (UsedItemLimit.h; this .obj by the address): the job is asserted,
// then tested again.
BOOL CCompositeItemWork::BuildInsertQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    return FALSE;
}

// CCompositeItemWork::vf06
BOOL CCompositeItemWork::BuildDeleteQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    return FALSE;
}

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_pPeer = NULL;
}

// 0x650970: the vftable store, then a jump into slot 9's body.
CTimedJob::~CTimedJob()
{
    CTimedJob::Slot09();
}

// CTimedJob::vf01 (0x650C90)
INT_PTR CTimedJob::BuildSaveQuery(std::string* pstrQuery)
{
    pstrQuery->clear();
    INT_PTR nResult = 0;
    if (m_pRecord)
    {
        nResult = GetRecord()->GetID();
        if (nResult)
            return GetRecord()->BuildUpdate(*pstrQuery, -1);
    }
    return nResult;
}

// CTimedJob::vf02 (0x650C20): the second assert only fires for a record that has an ID.
void CTimedJob::SetRecordID(int nID)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return;
    }
    if (GetRecord()->GetID())
        BSAssertFail();
    GetRecord()->SetID(nID);
}

// CTimedJob::vf03 (0x650C50)
int CTimedJob::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                          int /*nArg4*/)
{
    if (m_pRecord)
        BSAssertFail();
    m_pPeer = pMgr;
    m_pOwner = pOwner;
    m_pRecord = pRecord;
    Slot13();
    return 1;
}

// CTimedJob::vf04 (0x6500A0)
int CTimedJob::GetTimeToKeep()
{
    return GetRecord()->GetTimeToKeep();
}

// CTimedJob::vf05 (0x6500B0)
int CTimedJob::GetData1()
{
    return GetRecord()->GetData1();
}

// CTimedJob slot 6 (0x650980): the getters run from JID back to CharID (the push order of the
// format).
BOOL CTimedJob::BuildInsertQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    ITimedJobCommonData* pRecord = GetRecord();
    char szQuery[0xC00];
    memset(szQuery, 0, sizeof(szQuery));
    int nJID = pRecord->GetJID();
    __int64 nSerial64 = pRecord->GetSerial64();
    int nData8 = pRecord->GetData8();
    int nData7 = pRecord->GetData7();
    int nData6 = pRecord->GetData6();
    int nData5 = pRecord->GetData5();
    int nData4 = pRecord->GetData4();
    int nData3 = pRecord->GetData3();
    int nData2 = pRecord->GetData2();
    int nData1 = pRecord->GetData1();
    int nTimeToKeep = pRecord->GetTimeToKeep();
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    int nCharID = pRecord->GetCharID();
    if (StringCchPrintfA(szQuery, 0xC00,
                         "{?=CALL _ADDTIMEDJOB (%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%I64d,%d)}",
                         nCharID, byCategory, nJobID, nTimeToKeep, nData1, nData2, nData3,
                         nData4, nData5, nData6, nData7, nData8, nSerial64, nJID))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 7 (0x650AF0): a failed format is asserted, the string is still assigned.
BOOL CTimedJob::BuildDeleteQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!GetRecordID())
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d", GetRecordID()))
        BSAssertFail();
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 9 (0x650BA0)
int CTimedJob::Slot09()
{
    ITimedJobCommonData* pRecord = GetRecord();
    if (pRecord)
    {
        if (g_pShardDB)
        {
            CDBTable* pTable = pRecord->GetOwner();
            if (pTable)
                pTable->FreeRecord(pRecord);                            // sub_972210
            else
                LogPrintf(0x2000000,
                    "TimedJob \xb0\xb4\xc3\xbc \xbb\xe8\xc1\xa6\xc7\xcf\xb7\xc1 \xc7\xcf\xb4\xc2\xb5\xa5 "
                    "m_pData\xb4\xc2 NULL \xc0\xcc \xbe\xc6\xb4\xcf\xc1\xf6\xb8\xb8 OwnerTable\xc0\xbb "
                    "\xc3\xa3\xc0\xbb \xbc\xf6 \xbe\xf8\xb4\xd9!");
        }
        m_pRecord = NULL;
    }
    int nResult = (int)(INT_PTR)m_pPeer;
    if (m_pPeer)
    {
        nResult = m_pPeer->RemoveFromKinds(this);
        m_pPeer = NULL;
    }
    m_pOwner = NULL;
    m_f0C = 0.0f;
    return nResult;
}

// ReturnConst_0_6 (0x559C70, shared by several vtables)
int CTimedJob::Slot11()
{
    return 0;
}

// nullsub_1 (0x66B100, shared): empty; eax is left as it was (0 here).
int CTimedJob::Slot13()
{
    return 0;
}

// nullsub_2 (0x9371F0, shared)
void CTimedJob::OnOwnerStateChanged(int /*nKind*/, int /*nValue*/)
{
}

// sub_650C00
// sub_6508F0 (chunk 95)
BOOL CTimedJobManager::HasJob(CTimedJob* pJob)
{
    return m_setJobs.find(pJob) != m_setJobs.end();
}

// sub_650C00
int CTimedJob::GetRecordID()
{
    if (m_pRecord)
        return GetRecord()->GetID();
    return 0;
}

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
    m_f0C = fElapsed + m_f0C;
    m_fTick = fElapsed + m_fTick;
    if (m_fTick > 1.0)
    {
        DWORD dwSeconds = (DWORD)(__int64)m_fTick;
        if (pRecord->GetData2() == 1)
        {
            DWORD dwNow = (DWORD)time(NULL);
            if ((DWORD)pRecord->GetTimeToKeep() <= dwNow)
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
        void* pBuff =
            pOwner->m_SkillBlock.FindBuff((DWORD)pRecord->GetJobID(), 0);
        if (pBuff)
            Buff_End(pBuff, 1);
        // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
        m_pPeer->LogItem(111, 0, 0, 0, RecordOf(this)->GetJobID(), NULL, (CGItem*)m_pRecord,
                         NULL);
    }
    return m_bActive;
}

// CTJ_SkillKeeper::vf09 (0x650D20)
int CTJ_SkillKeeper::Slot09()
{
    int nResult = CTimedJob::Slot09();
    m_fTick = 0.0f;
    m_bStopRequested = 0;
    return nResult;
}

// CTJ_SkillKeeper::vf10 (0x650CE0). The binary's eax is a pool leftover.
void __stdcall CTJ_SkillKeeper::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperPool.Free(this);
}

// CTJ_SkillKeeper::vf12 (0x650E70): the target block's +0x18 is the duration in ms and +0x1C the
// job's trigger; the action (state 0x3000, kind 2) joins the owner's buffs, the cast is announced
// (0xB070 kind 1, 0xB071 kind 1) and gets a second parameter block (the first goes back to its
// pool) whose action ID (+0x0C, as the pool left it) goes out with 0x3206 {8 and the COS game ID
// / 0, action ID, duration}; then the overlaps are set and the skill is engaged.
void CTJ_SkillKeeper::Start()
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_fTick = 0.0f;
    BOOL bValid = pRecord->GetTimeToKeep() != 0;
    if (pRecord->GetData2() == 1)
        bValid = (DWORD)time(NULL) < (DWORD)pRecord->GetTimeToKeep();
    if (!bValid)
    {
        m_bActive = 0;
        return;
    }
    BYTE* pTargets = SkillTargetBlock_New();
    BYTE* pParams = SkillParamBlock_New();
    CSkillAction* pAction = SkillAction_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->byFlag = 12;
    DWORD* pdwDuration = (DWORD*)(pTargets + 0x18);
    LONG nSeconds;
    if (pRecord->GetData2() == 1)
    {
        CDateTime dtNow((__time32_t)time(NULL));
        CDateTime dtEnd((__time32_t)pRecord->GetTimeToKeep());
        CTimeSpan span(dtEnd - dtNow);
        nSeconds = span.GetTotalSeconds();
    }
    else
    {
        nSeconds = pRecord->GetTimeToKeep();
    }
    *pdwDuration = 1000 * nSeconds;
    pBlock->dwSkillID = (DWORD)pRecord->GetJobID();
    *(void**)(pTargets + 0x1C) = &m_Trigger;
    // BUG(GS-1351): an unknown skill ID of the record is read through NULL.
    const CSkillData* pSkill = FindRefSkill((DWORD)RecordOf(this)->GetJobID());
    if (*pdwDuration > *SkillData_Ptr(pSkill, SKILLPTR_dura))
    {
        const char* pszCode = reinterpret_cast<const RefSkill*>(pSkill)->Basic_Code.c_str();
        if (CompareStringA(LOCALE_USER_DEFAULT, 0, pszCode, lstrlenA(pszCode),
                           "SKILL_MALL_PRE_APRU_4W_01",
                           lstrlenA("SKILL_MALL_PRE_APRU_4W_01")) != CSTR_EQUAL)
        {
            *pdwDuration = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
    }
    *(BYTE**)((BYTE*)pAction + 0x14) = pTargets;
    *(BYTE**)((BYTE*)pAction + 0x18) = pParams;
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
    *(WORD*)((BYTE*)pAction + 6) = 0x3000;
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    *(DWORD*)((BYTE*)pAction + 0x0C) = 2;
    CGObjChar* pOwner = (CGObjChar*)m_pOwner;
    CGCharSkillBlock& block = pOwner->m_SkillBlock;
    block.AddAction(pAction);
    block.SendCastStart(SkillAction_Params(pAction), *(WORD*)((BYTE*)pAction + 6),
                        SkillAction_Targets(pAction));
    block.SendResult(1, 0, *(DWORD*)(SkillAction_Params(pAction) + 0x0C), 0);
    BYTE* pNewParams = NewSkillParams(pSkill);
    SkillActorData_Delete((Skill::sSkillActorData**)((BYTE*)pAction + 0x18));
    *(BYTE**)((BYTE*)pAction + 0x18) = pNewParams;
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
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x0C, 4);
        pMsg->WriteBytes(pdwDuration, 4);
        m_pPeer->SendMsg(pMsg);
    }
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    const RefSkill* pRow = reinterpret_cast<const RefSkill*>(pSkill);
    if (pRow->Action_Overlap)
        block.SetOverlapBits((DWORD)pRow->Action_Overlap, 0);
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2)
        block.SetOverlapBits(*pOvl2, 0);
    EngageSkill(pOwner, pAction);
    m_bActive = 1;
}

// sub_651480
int CTJ_SkillKeeper::OnTrigger(DWORD dwKind, DWORD dwArg)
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
    BYTE* pTargets = SkillTargetBlock_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->byFlag = 0;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->dwSkillID = dwSkillID;
    // BUG(GS-1351): an unknown skill ID is read through NULL here too.
    const CSkillData* pSkill = FindRefSkill(dwSkillID);
    const DWORD* pDura = SkillData_Ptr(pSkill, SKILLPTR_dura);
    WORD wError;
    if (pDura)
    {
        if (*(DWORD*)(pTargets + 0x18) > *pDura)
        {
            BSAssertFail();
            *(DWORD*)(pTargets + 0x18) = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
        wError = CheckSkillPreEngageCondition_2(pChar, pTargets, 255, NULL);
    }
    else
    {
        BSAssertFail();
        wError = 0x3003;
    }
    SkillTargetBlock_Delete(&pTargets);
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

// ---------------------------------------------------------------------------------------------
// CTJ_PenaltyKeeper (chunk 53)

namespace
{

const int PENALTY_PK_PERIOD = 172800;     // seconds of one TotalPK point (two days)

// The packed local time (PackedDateTime.h) as a point in time.
CDateTime PenaltyKeeper_PackedToDateTime(DWORD dwPacked)
{
    return CDateTime((dwPacked & 0x3F) + 2000, (dwPacked >> 6) & 0xF, (dwPacked >> 10) & 0x1F,
                     (dwPacked >> 15) & 0x1F, (dwPacked >> 20) & 0x3F, dwPacked >> 26);
}

// The PC record of the owner (+0x34).
inline CInstancePC* PenaltyKeeper_PCRecord(void* pOwner)
{
    return (CInstancePC*)((CGObj*)pOwner)->m_pRecord;
}

}  // namespace

// CTJ_PremiumKeeper::ctor (0x650260)
CTJ_PremiumKeeper::CTJ_PremiumKeeper()
{
    m_f14 = 0.0f;
    m_f18 = 0.0f;
    m_dw20 = 0;
    m_f1C = 0.0f;
}

// sub_6502C0 (the eh vector destructor of the pool): CTimedJob's destructor only.
CTJ_PremiumKeeper::~CTJ_PremiumKeeper()
{
}

// CTJ_CoolTimeKeeper::ctor (0x650310)
CTJ_CoolTimeKeeper::CTJ_CoolTimeKeeper()
{
}

// sub_650370 (the eh vector destructor of the pool): CTimedJob's destructor only.
CTJ_CoolTimeKeeper::~CTJ_CoolTimeKeeper()
{
}

// CTJ_CompositeItemKeeper::ctor (0x650520)
CTJ_CompositeItemKeeper::CTJ_CompositeItemKeeper()
{
    m_pWork = NULL;
}

// 0x6503C0
CTJ_PenaltyKeeper::CTJ_PenaltyKeeper()
{
    m_bActive = 1;
}

// sub_650420
CTJ_PenaltyKeeper::~CTJ_PenaltyKeeper()
{
}

// CTJ_PenaltyKeeper::vf01
INT_PTR CTJ_PenaltyKeeper::BuildSaveQuery(std::string* pstrQuery)
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        DWORD dwPacked = 0;
        PackedDateTime_GetLocal(&dwPacked);
        GetRecord()->SetData1((int)dwPacked);
        return CTimedJob::BuildSaveQuery(pstrQuery);
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
    return CTimedJob::BuildSaveQuery(pstrQuery);
}

// CTJ_PenaltyKeeper::vf03: the TimeToKeep is time(0) plus the span (CTimeSpan::operator+=).
int CTJ_PenaltyKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                  ITimedJobCommonData* pRecord, int bNew)
{
    int nResult = CTimedJob::Initialize(pMgr, pOwner, pRecord, 0);
    if (!nResult)
        return nResult;
    CTimeSpan spanAdd;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        if (!pOwner->IsPC())
        {
            BSAssertFail();
            return 0;
        }
        if (PenaltyKeeper_PCRecord(pOwner)->PKPenaltyPoint <= 0)
            return 1;
        LogPrintf(0x2000001, "kek! PenaltyKeeper created but you have penalty points still... "
                  "-_-; [ID: %s]", pOwner->GetCharName());
        m_bActive = 0;
        return 1;
    case 1:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(3, 0, 0, 0);
        break;
    case 2:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(7, 0, 0, 0);
        break;
    case 3:
    case 4:
    case 5:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(0, 0, 0, pRecord->GetTimeToKeep());
        break;
    case 7:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(604800);
        break;
    case 8:
    case 9:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(86400);
        break;
    case 10:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(259200);
        break;
    default:
        BSAssertFail();
        return 0;
    }
    CTimeSpan spanEnd((LONG)_time32(NULL));
    spanEnd += spanAdd;
    pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    return 1;
}

// CTJ_PenaltyKeeper::vf08: JobID 0 counts the TimeToKeep (unsigned, as a double) down; at the
// end one TotalPK point goes (slot 17) and a new period starts while points are left. The
// other JobIDs check the end time every 10 seconds of the tick (+0x0C, a float).
int CTJ_PenaltyKeeper::Update(float fElapsed)
{
    if (!m_bActive)
        return 0;
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        double dTime = (double)(DWORD)GetRecord()->GetTimeToKeep();
        if (fElapsed >= dTime)
        {
            int nLeft = OffsetTotalPK(-1, 1);
            if (nLeft > 0)
            {
                GetRecord()->SetTimeToKeep(PENALTY_PK_PERIOD);
                return 1;
            }
            GetRecord()->SetTimeToKeep(0);
            return 0;
        }
        dTime = (double)(DWORD)GetRecord()->GetTimeToKeep();
        GetRecord()->SetTimeToKeep((int)(__int64)(dTime - fElapsed));
        return 1;
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    {
        float fTick = m_f0C + fElapsed;
        m_f0C = fTick;
        if (m_f0C < 10.0f)
            return m_bActive;
        CDateTime now = CDateTime::GetCurrent();
        CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
        if ((end - now).GetTotalSeconds() > 0)
        {
            m_f0C = (float)(m_f0C - 10.0);
            return m_bActive;
        }
        m_bActive = 0;
        return 0;
    }
    default:
        BSAssertFail();
        return 0;
    }
}

// The dynamic initializer 0x6576C0 (SetName 0x6591D0 with the class name).
CChunkAllocatorST<CTJ_PenaltyKeeper> g_TJPenaltyKeeperPool(NULL, 0, 500, "CTJ_PenaltyKeeper");

// CTJ_PenaltyKeeper::vf10
void CTJ_PenaltyKeeper::ReturnToPool()
{
    Slot09();
    g_TJPenaltyKeeperPool.Free(this);
}

// CTJ_PenaltyKeeper::vf12. JobID 0: a record without Data1 gets the packed local time; the
// seconds since that time (0 or less: nothing) against the TimeToKeep plus one period per
// TotalPK point beyond the first: past it the PK points are cleared (slot 16) and the job
// stops, else the points of the elapsed periods go (slot 17, the absolute value of
// TotalPK - periods left - 1) and the rest of the current period is the TimeToKeep. JobIDs 3 ..
// 5 send 0x320C {2, JobID, the seconds to the end} through the manager (its slot 8 also gets a
// NULL message).
void CTJ_PenaltyKeeper::Start()
{
    m_bActive = 1;
    BYTE byKind;
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        if (!GetRecord()->GetData1())
        {
            DWORD dwPacked = 0;
            PackedDateTime_GetLocal(&dwPacked);
            GetRecord()->SetData1((int)dwPacked);
        }
        CDateTime start = PenaltyKeeper_PackedToDateTime((DWORD)GetRecord()->GetData1());
        CDateTime now((__time32_t)_time32(NULL));
        int nElapsed = (now - start).GetTotalSeconds();
        if (nElapsed <= 0)
            return;
        int nTotalPK = GetTotalPK();
        int nLimit = GetRecord()->GetTimeToKeep() + PENALTY_PK_PERIOD * nTotalPK -
                     PENALTY_PK_PERIOD;
        if (nElapsed >= nLimit)
        {
            ClearPK(1);
            GetRecord()->SetTimeToKeep(0);
            m_bActive = 0;
            return;
        }
        int nRemain = nLimit - nElapsed;
        int nPoints = abs(nTotalPK - nRemain / PENALTY_PK_PERIOD - 1);
        if (nPoints > 0)
            OffsetTotalPK(-nPoints, 1);
        GetRecord()->SetTimeToKeep(nRemain % PENALTY_PK_PERIOD);
        return;
    }
    case 1:
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
        m_bActive = 1;
        return;
    case 3:
        byKind = 3;
        break;
    case 4:
        byKind = 4;
        break;
    case 5:
        byKind = 5;
        break;
    default:
        BSAssertFail();
        return;
    }
    m_bActive = 1;
    CDateTime now = CDateTime::GetCurrent();
    CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
    DWORD dwRemain = (DWORD)(end - now).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(0x320C);
    if (pMsg)
    {
        BYTE byType = 2;
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&dwRemain, 4);
    }
    m_pPeer->SendMsg(pMsg);
}

// CTJ_PenaltyKeeper::vf13. eax is not kept (the base's slot 13 is empty; the caller ignores it).
int CTJ_PenaltyKeeper::Slot13()
{
    if (!m_pPeer)
        return 0;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        m_pPeer->RegisterPKStateJob(this);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
    return 0;
}

// CTJ_PenaltyKeeper::vf14
void CTJ_PenaltyKeeper::OnOwnerStateChanged(int nKind, int nValue)
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
        if (nKind == 7 && (BYTE)nValue == 2)
        {
            if (GetPKPenaltyPoint())
                m_bActive = 0;
            else
                LogPrintf(0x2000001, "kek! PenaltyKeeper State Error [ID: %s]",
                          ((CGObj*)m_pOwner)->GetCharName());
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
}

// CTJ_PenaltyKeeper::vf15
int CTJ_PenaltyKeeper::GetTotalPK()
{
    if (((CGObj*)m_pOwner)->IsPC())
        return PenaltyKeeper_PCRecord(m_pOwner)->TotalPK;
    BSAssertFail();
    return 0;
}

// CTJ_PenaltyKeeper::vf16: the binary returns ClearPK's / the assert's eax (not kept).
void CTJ_PenaltyKeeper::ClearPK(BOOL bSave)
{
    if (((CGObj*)m_pOwner)->IsPC())
        ((CGObjPC*)m_pOwner)->ClearPK(bSave);
    else
        BSAssertFail();
}

// CTJ_PenaltyKeeper::vf17
int CTJ_PenaltyKeeper::OffsetTotalPK(int nAmount, BOOL bSave)
{
    if (((CGObj*)m_pOwner)->IsPC())
        return ((CGObjPC*)m_pOwner)->OffsetTotalPK(nAmount, bSave);
    BSAssertFail();
    return 0;
}

// CTJ_PenaltyKeeper::vf18
int CTJ_PenaltyKeeper::GetPKPenaltyPoint()
{
    if (((CGObj*)m_pOwner)->IsPC())
        return PenaltyKeeper_PCRecord(m_pOwner)->PKPenaltyPoint;
    BSAssertFail();
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CTJ_SpecialTradeKeeper and the constructor of CTJ_OpenMarketTicketKeeper (chunk 67). The
// pools follow the other TJ pools (500 per block; their dynamic initializers are not ported).

CChunkAllocatorST<CTJ_SpecialTradeKeeper> g_TJSpecialTradeKeeperPool(NULL, 0, 500,
                                                                    "CTJ_SpecialTradeKeeper");

// 0x651870 (the ICF thunk of CreateJob's category 7): a job from the pool.
CTimedJob* TJ_SpecialTradeKeeper_PoolAlloc()
{
    return g_TJSpecialTradeKeeperPool.Alloc();
}

namespace
{

const WORD MSG_SPECIAL_TRADE_TIME       = 0x320C;

const BYTE SPECIAL_TRADE_TIME_KIND      = 7;

}  // namespace

// CTJ_SpecialTradeKeeper::ctor
CTJ_SpecialTradeKeeper::CTJ_SpecialTradeKeeper()
{
}

// CTJ_SpecialTradeKeeper::vf03. CTimeSpan(days, 0, minutes, seconds) (sub_975400).
int CTJ_SpecialTradeKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                       ITimedJobCommonData* pRecord, int nArg4)
{
    if (!CTimedJob::Initialize(pMgr, pOwner, pRecord, 0))
        return 0;
    if ((BYTE)nArg4 != 1)
        return 1;
    CTimeSpan spanAdd;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        spanAdd = CTimeSpan(36500, 0, 1, 0);
        break;
    case 1:
        spanAdd = CTimeSpan(0, 0, 10, 0);
        break;
    default:
        BSAssertFail();
        return 0;
    }
    CTimeSpan spanEnd((LONG)time(NULL));
    spanEnd += spanAdd;
    pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    return 1;
}

// CTJ_SpecialTradeKeeper::vf08
int CTJ_SpecialTradeKeeper::Update(float fElapsed)
{
    float fSum = fElapsed + m_f0C;
    m_f0C = fSum;
    if ((double)fSum >= 10.0)
    {
        switch (GetRecord()->GetJobID())
        {
        case 0:
            break;
        case 1:
        {
            CDateTime dtNow = CDateTime::GetCurrent();
            CDateTime dtEnd(GetRecord()->GetTimeToKeep());
            if ((dtEnd - dtNow).GetTotalSeconds() <= 0)
                return 0;
            break;
        }
        default:
            BSAssertFail();
            return 0;
        }
        m_f0C = m_f0C - 10.0f;
    }
    return 1;
}

// CTJ_SpecialTradeKeeper::vf10
void CTJ_SpecialTradeKeeper::ReturnToPool()
{
    Slot09();
    g_TJSpecialTradeKeeperPool.Free(this);
}

// CTJ_SpecialTradeKeeper::vf12
void CTJ_SpecialTradeKeeper::Start()
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
        return;
    case 1:
        break;
    default:
        BSAssertFail();
        return;
    }
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd(GetRecord()->GetTimeToKeep());
    int nSeconds = (dtEnd - dtNow).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_SPECIAL_TRADE_TIME);
    if (!pMsg)
        return;
    BYTE byKind = SPECIAL_TRADE_TIME_KIND;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&nSeconds, 4);
    m_pPeer->SendMsg(pMsg);
}

// ---------------------------------------------------------------------------------------------
// CTJ_NoneSkillExpDateJob (chunk 76). The pool follows the other TJ pools (500 per block; its
// dynamic initializer is not ported).

CChunkAllocatorST<CTJ_NoneSkillExpDateJob> g_TJNoneSkillExpDateJobPool(NULL, 0, 500,
                                                                      "CTJ_NoneSkillExpDateJob");

// 0x651540 (the ICF thunk of CreateJob's category 4): a job from the pool.
CTimedJob* TJ_NoneSkillExpDateJob_PoolAlloc()
{
    return g_TJNoneSkillExpDateJobPool.Alloc();
}

namespace
{

const WORD MSG_NONE_SKILL_EXP_START     = 0x3209;

const WORD MSG_NONE_SKILL_EXP_REMAIN    = 0x320A;

const WORD MSG_NONE_SKILL_EXP_END       = 0x320B;

}  // namespace

// CTJ_NoneSkillExpDateJob::ctor
CTJ_NoneSkillExpDateJob::CTJ_NoneSkillExpDateJob()
{
    m_bActive = 1;
    m_dwInterval = 3600;
}

// sub_6517F0
int CTJ_NoneSkillExpDateJob::GetRemainSeconds()
{
    CDateTime dtNow((__time32_t)time(NULL));
    CDateTime dtEnd(GetRecord()->GetTimeToKeep());
    if (!(dtNow < dtEnd))
        return 0;
    return CTimeSpan(dtEnd - dtNow).GetTotalSeconds();
}

// CTJ_NoneSkillExpDateJob::vf08
int CTJ_NoneSkillExpDateJob::Update(float fElapsed)
{
    unsigned int nNow = (unsigned int)time(NULL);
    if (nNow > (unsigned int)GetRecord()->GetTimeToKeep())
    {
        m_bActive = 0;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_END);
        if (pMsg)
        {
            int nData1 = GetRecord()->GetData1();
            int nJobID = GetRecord()->GetJobID();
            pMsg->WriteBytes(&nJobID, 4);
            pMsg->WriteBytes(&nData1, 4);
            m_pPeer->SendMsg(pMsg);
        }
        return m_bActive;
    }
    float fSum = m_fTick + fElapsed;
    m_fTick = fSum;
    float fInterval = (float)(double)m_dwInterval;
    if (fInterval < fSum)
    {
        m_fTick = fSum - fInterval;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_REMAIN);
        if (pMsg)
        {
            int nData1 = GetRecord()->GetData1();
            int nRemain = GetRemainSeconds();
            int nJobID = GetRecord()->GetJobID();
            pMsg->WriteBytes(&nJobID, 4);
            pMsg->WriteBytes(&nRemain, 4);
            pMsg->WriteBytes(&nData1, 4);
            m_pPeer->SendMsg(pMsg);
        }
    }
    return m_bActive;
}

// CTJ_NoneSkillExpDateJob::vf09
int CTJ_NoneSkillExpDateJob::Slot09()
{
    int nResult = CTimedJob::Slot09();
    m_fTick = 0.0f;
    return nResult;
}

// CTJ_NoneSkillExpDateJob::vf10
void CTJ_NoneSkillExpDateJob::ReturnToPool()
{
    Slot09();
    g_TJNoneSkillExpDateJobPool.Free(this);
}

// CTJ_NoneSkillExpDateJob::vf12
void CTJ_NoneSkillExpDateJob::Start()
{
    m_fTick = 0.0f;
    unsigned int nNow = (unsigned int)time(NULL);
    if (nNow >= (unsigned int)GetRecord()->GetTimeToKeep())
    {
        m_bActive = 0;
        return;
    }
    // BUG(GS-2713): a NULL packet is released or sent below.
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_START);
    if (pMsg)
    {
        int nData1 = GetRecord()->GetData1();
        int nRemain = GetRemainSeconds();
        int nJobID = GetRecord()->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nRemain, 4);
        pMsg->WriteBytes(&nData1, 4);
    }
    if (GetRecord()->GetJobID())
    {
        BSAssertFail();
        g_pBSNet->ReleaseMsg(pMsg);
        return;
    }
    m_dwInterval = 3600;
    m_bActive = 1;
    m_pPeer->SendMsg(pMsg);
}
// CTJ_OpenMarketTicketKeeper::ctor
CTJ_OpenMarketTicketKeeper::CTJ_OpenMarketTicketKeeper()
{
}

#include "SR_GameServer/Object/GObjChar.h"            // CGObjChar::m_pCmdSource
#include "SR_GameServer/CmdSrcNet.h"            // CCmdSource
#include "SR_GameServer/Object/GObjMoverByCmd.h"       // GOBJ_MOVE_INFO, MoveInfo_Write
#include "SR_GameServer/Event/EventArg.h"             // CGameWorldLayer::GetUsers
#include "NavMesh_New/RegionID.h"               // RegionID::GetOffsetXZ

// LINKGAP pass: the former placeholder of GItemExpendable.h is CTJ_SkillKeeper::CanEngage
// (sub_650D40, skill ID in eax, target in ebx).
BOOL GObjChar_CanTakeSkill(DWORD dwSkillID, CGObj* pTarget)
{
    return CTJ_SkillKeeper::CanEngage(dwSkillID, static_cast<CGObjChar*>(pTarget));
}

// CTJ_CharParamKeeper::ctor (the map is built by sub_656A10)
CTJ_CharParamKeeper::CTJ_CharParamKeeper()
{
    m_adwActive[0] = 0;
    m_adwActive[1] = 0;
    m_adwActive[2] = 0;
    m_adwActive[3] = 0;
}

// CTJ_EnterWorldGroupKeeper::ctor
CTJ_EnterWorldGroupKeeper::CTJ_EnterWorldGroupKeeper()
{
}

// sub_6508A0
CTJ_EnterWorldGroupKeeper::~CTJ_EnterWorldGroupKeeper()
{
}
