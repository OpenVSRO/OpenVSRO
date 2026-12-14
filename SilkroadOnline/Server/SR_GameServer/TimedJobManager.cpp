#include "SR_GameServer/TimedJobManager.h"

#include "SR_GameServer/TJ_SkillKeeper.h"
#include "SR_GameServer/TJ_SpecialTradeKeeper.h"
#include "SR_GameServer/TJ_NoneSkillExpDateJob.h"
#include "SR_GameServer/TJ_OpenMarketTicketKeeper.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_EnterWorldGroupKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CoolTimeKeeper.h"
#include "SR_GameServer/TJ_CompositeItemKeeper.h"

#include <algorithm>

#include <string.h>
#include <time.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"          // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/GameExtern.h"           // DBTable_CreateBoundHelper
#include "SR_GameServer/InstanceItem.h"         // GameDBJob_Post
#include "SR_GameServer/Transaction.h"          // CLogBuilder
#include "SR_GameServer/OpenMarketMgr.h"        // COpenMarketMgr::UpdateOpenMarketGoods
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/SkillData.h"           // Skill::sSkillActor, sSkillActorData
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*
#include "BSLib/DB/Database.h"

// sub_655970: the set, then the 17 vectors; the owner stays uninitialised.
CTimedJobManager::CTimedJobManager()
{
}

// sub_655A50: the vectors, then the set (members only).
CTimedJobManager::~CTimedJobManager()
{
}

// sub_655AC0: each job's slot 10 runs before the set iterator moves on.
void CTimedJobManager::Clear()
{
    m_pOwner = NULL;
    for (int i = 0; i < TIMED_JOB_KIND_COUNT; ++i)
        m_avecJobsByKind[i].clear();
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->ReturnToPool();
    m_setJobs.clear();
}

// sub_655F10: the record's slots 26 (category) then 27 (job ID) are read before slot 1.
BOOL CTimedJobManager::Init(CGObjChar* pOwner, CDBRecordList* pList)
{
    m_pOwner = pOwner;
    CDBRecordList::iterator it = pList->begin();
    while (it != pList->end())
    {
        ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(*it);
        BYTE byCategory = pRecord->GetCategory();
        // Equipment and its granted skills are ready by Start(), after character loading.
        CTimedJob* pJob = byCategory == 0 && pRecord->GetData1() == CTJ_SkillKeeper::DEVIL_SPIRIT_JOB
            ? g_TJSkillKeeperPool.Alloc() : CreateJob(byCategory, pRecord->GetJobID());
        if (!pJob)
        {
            // The record is skipped (the original keeps it the current one and logs it forever).
            BSAssertFail();
            LogPrintf(0x2000001,
                      "\xbf\xc0\xc0\xd7 \xbe\xcb \xbc\xf6 \xbe\xf8\xb4\xc2 TimedJob \xc0\xcc "
                      "\xc0\xd6\xb4\xd9!!! [Job Category: %d]",
                      byCategory);
            ++it;
            continue;
        }
        if (!pJob->Initialize(this, pOwner, pRecord, 0))
        {
            BSAssertFail();
            pJob->ReturnToPool();
            return FALSE;
        }
        m_setJobs.insert(pJob);
        it = pList->erase(it);
    }
    return TRUE;
}

// sub_656060: the set iterator is incremented after the slot call (a job that leaves the set in
// slot 12 invalidates it, as in the binary).
void CTimedJobManager::Start()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->Start();
}

// sub_6560C0: the iterator moves on before slot 8 runs; an ended job is removed from the set
// at its old position.
void CTimedJobManager::Update(float fElapsed)
{
    std::set<CTimedJob*>::iterator it = m_setJobs.begin();
    while (it != m_setJobs.end())
    {
        std::set<CTimedJob*>::iterator itCur = it++;
        CTimedJob* pJob = *itCur;
        if (!pJob->Update(fElapsed))
        {
            DeleteJobRecord(pJob);
            m_setJobs.erase(itCur);
            pJob->ReturnToPool();
        }
    }
}

// sub_656170: only the first such job.
void CTimedJobManager::RemoveTradeJob()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        CTimedJob* pJob = *it;
        ITimedJobCommonData* pRecord = (ITimedJobCommonData*)pJob->m_pRecord;
        if (pRecord->GetCategory() == 7 && !pRecord->GetJobID())
        {
            DeleteJobRecord(pJob);
            m_setJobs.erase(it);
            pJob->ReturnToPool();
            return;
        }
    }
}

// sub_656220: one local string serves every job.
void CTimedJobManager::CollectUpdateQueries(TimedJobQueryList* pQueries)
{
    std::string strQuery;
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        (*it)->BuildSaveQuery(&strQuery);
        if (strQuery.length())
            pQueries->push_back(strQuery);
    }
}

// sub_655DA0
BOOL CTimedJobManager::AddGuildLeaveJob(DWORD dwCharID)
{
    CTimedJob* pJob = CreateJob(2, 1);
    if (!pJob)
        return FALSE;
    ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(CreateRecord());
    if (!pRecord)
        return FALSE;
    pRecord->SetCharID(dwCharID);
    pRecord->SetCategory(2);
    pRecord->SetJobID(1);
    pRecord->SetTimeToKeep(259200);
    pRecord->SetData1(1);
    pRecord->SetData2(0);
    pRecord->SetData3(0);
    pRecord->SetData4(0);
    pRecord->SetData5(0);
    pRecord->SetData6(0);
    pRecord->SetData7(0);
    pRecord->SetData8(0);
    pRecord->SetSerial64(0);
    pRecord->ClearAllDirty();
    if (!pJob->Initialize(this, m_pOwner, pRecord, 1))
    {
        if (!pJob->m_pRecord)
        {
            pRecord->GetOwner()->FreeRecord(pRecord);
            pJob->ReturnToPool();
            return FALSE;
        }
        pJob->ReturnToPool();
        return FALSE;
    }
    AQ_TimedJob* pInsert = CreateInsertJob();
    if (!pInsert->Init((CGObj*)m_pOwner, pJob))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return FALSE;
    }
    pInsert->m_dwReleaseIfNoPC = 1;
    // PostInsertJob gives a job it cannot post back to its pool itself (the original returns it
    // a second time).
    if (!PostInsertJob(pInsert, 1))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    pInsert->OnUnpost();
    return TRUE;
}

// sub_656470: the binary checks each vector's iterators (_Xinvarg) and erases with memmove.
int CTimedJobManager::RemoveFromKinds(CTimedJob* pJob)
{
    int nKind = 0;
    do
    {
        std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[nKind];
        std::vector<CTimedJob*>::iterator it = std::find(vecJobs.begin(), vecJobs.end(), pJob);
        if (it != vecJobs.end())
            vecJobs.erase(it);
        ++nKind;
    }
    while (nKind < TIMED_JOB_KIND_COUNT);
    return nKind;
}

// sub_6563F0
void CTimedJobManager::RegisterPKStateJob(CTimedJob* pJob)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    std::vector<CTimedJob*>::iterator it = std::find(vecJobs.begin(), vecJobs.end(), pJob);
    if (it != vecJobs.end())
    {
        LogPrintf(0x1000000, "already registered timed job state handler !!!");
        return;
    }
    vecJobs.push_back(pJob);
}

// sub_656570
// sub_656370 (chunk 95). The binary returns slot 2's / the log's al.
BOOL CTimedJobManager::OnJobInserted(DWORD dwResult, CTimedJob* pTimedJob)
{
    if (HasJob(pTimedJob) && pTimedJob->GetRecord()->GetCategory() == 0
        && pTimedJob->GetData1() == CTJ_SkillKeeper::DEVIL_SPIRIT_JOB)
    {
        if (!dwResult)
        {
            m_setJobs.erase(pTimedJob);
            pTimedJob->ReturnToPool();
            return FALSE;
        }
        pTimedJob->SetRecordID((int)dwResult);
        return pTimedJob->Start();
    }
    if (!dwResult)
    {
        BSAssertFail();
        // CP949: "TimedJob DB Insert succeeded but the ID is NULL?" (0xB04DE4)
        return LogPrintf(0x2000000,
                         "\xC4\xCA! TimedJob DB Insert \xBC\xBA\xB0\xF8\xC7\xDF\xB4\xD9\xB8\xE7"
                         " \xBF\xD6 ID\xB0\xA1 NULL \xC0\xCC\xB3\xC4?");
    }
    if (HasJob(pTimedJob))
    {
        pTimedJob->SetRecordID((int)dwResult);
        return TRUE;
    }
    BSAssertFail();
    DWORD dwCharID = m_pOwner ? (DWORD)m_pOwner->GetID64() : 0;
    return LogPrintf(0x2000001,
                     "[Timed Job ReportLog] [%s] [Not found job] [InstanceID:%d] [CharID:%d]",
                     "CTimedJobManager::AQJobCompleted", dwResult, dwCharID);
}

// sub_656570
int CTimedJobManager::HasJobOfCategory(BYTE byCategory)
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        ITimedJobCommonData* pRecord = (ITimedJobCommonData*)(*it)->m_pRecord;
        if (pRecord && pRecord->GetCategory() == byCategory)
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Chunk 45

// sub_655BE0
int CTimedJobManager::AddJob(int nCategory, int nJobID, int nTimeToKeep, int nData1, int nData2,
                             int nData3, int nData4, int nData5, __int64 nSerial64, int nJID)
{
    const bool bStartAfterInsert = nCategory == 0 && nData1 == CTJ_SkillKeeper::DEVIL_SPIRIT_JOB;
    // The normal cast already validated the skill and started its cooldown.
    CTimedJob* pJob = bStartAfterInsert ? g_TJSkillKeeperPool.Alloc() : CreateJob((BYTE)nCategory, nJobID);
    if (!pJob)
        return 0;
    ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(CreateRecord());
    if (!pRecord)
    {
        pJob->ReturnToPool();
        return 0;
    }
    pRecord->SetCharID((int)GObj_Cast(m_pOwner)->GetID64());
    pRecord->SetCategory((BYTE)nCategory);
    pRecord->SetJobID(nJobID);
    pRecord->SetTimeToKeep(nTimeToKeep);
    pRecord->SetData1(nData1);
    pRecord->SetData2(nData2);
    pRecord->SetData3(nData3);
    pRecord->SetData4(nData4);
    pRecord->SetData5(nData5);
    pRecord->SetData6(0);
    pRecord->SetData7(0);
    pRecord->SetData8(0);
    pRecord->SetSerial64(nSerial64);
    pRecord->SetJID(nJID);
    pRecord->ClearAllDirty();
    if (!pJob->Initialize(this, m_pOwner, pRecord, 1))
    {
        if (!pJob->m_pRecord)
        {
            pRecord->GetOwner()->FreeRecord(pRecord);
            pJob->ReturnToPool();
            return 0;
        }
        pJob->ReturnToPool();
        return 0;
    }
    if (!bStartAfterInsert && !pJob->Start())
    {
        pJob->ReturnToPool();
        return 0;
    }
    AQ_TimedJob* pInsert = CreateInsertJob();
    if (!pInsert->Init((CGObj*)m_pOwner, pJob))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return 0;
    }
    // As in AddGuildLeaveJob: a job PostInsertJob cannot post is back in its pool already.
    if (!PostInsertJob(pInsert, 1))
    {
        pJob->ReturnToPool();
        return 0;
    }
    m_setJobs.insert(pJob);     // sub_656BF0
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Chunk 60

namespace
{

// 0xB04DAC (CP949: "Oops, there is an unknown TimedJob!!! [Job Category: %d]"; the string of
// CTimedJobManagerForPet::CreateJob too).
const char s_szUnknownTimedJob[] =
    "\xBF\xC0\xC0\xD7 \xBE\xCB \xBC\xF6 \xBE\xF8\xB4\xC2 TimedJob \xC0\xCC \xC0\xD6\xB4\xD9"
    "!!! [Job Category: %d]";

}  // namespace

// CTimedJobManager::vf01. The pools are reached through ICF jump thunks (0x650CD0 skill,
// 0x651AD0 penalty, 0x654EE0 char param, 0x655750 world group, the others in the header).
CTimedJob* CTimedJobManager::CreateJob(BYTE byCategory, int nJobID)
{
    switch (byCategory)
    {
    case 0:
        if (!CTJ_SkillKeeper::CanEngage((DWORD)nJobID, m_pOwner))
            return NULL;
        return g_TJSkillKeeperPool.Alloc();
    case 1:
        return NULL;
    case 2:
        return g_TJPenaltyKeeperPool.Alloc();
    case 3:
    case 9:
        return g_TJPremiumKeeperPool.Alloc();             // 0x652460
    case 4:
        return TJ_NoneSkillExpDateJob_PoolAlloc();
    case 5:
        return g_TJCompositeItemKeeperPool.Alloc();       // 0x654BF0
    case 6:
        return g_TJCoolTimeKeeperPool.Alloc();            // 0x6537D0
    case 7:
        return TJ_SpecialTradeKeeper_PoolAlloc();
    case 10:
        return g_TJCharParamKeeperPool.Alloc();
    case 11:
        return TJ_OpenMarketTicketKeeper_PoolAlloc();
    case 12:
        return g_TJEnterWorldGroupKeeperPool.Alloc();
    default:
        BSAssertFail();
        LogPrintf(0x2000001, s_szUnknownTimedJob, byCategory);
        return NULL;
    }
}

// sub_6508F0 (chunk 95)
BOOL CTimedJobManager::HasJob(CTimedJob* pJob)
{
    return m_setJobs.find(pJob) != m_setJobs.end();
}
