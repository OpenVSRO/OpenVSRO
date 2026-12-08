#include "TJ_PenaltyKeeper.h"
#include "TJ_PremiumKeeper.h"
#include "TJ_CoolTimeKeeper.h"
#include "TJ_CharParamKeeper.h"
#include "TJ_CompositeItemKeeper.h"

#include <algorithm>

#include <string.h>
#include <time.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/RefData/RefRecords.h"
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerCommon/RefData/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"          // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"
#include "SR_GameServer/GameExtern.h"           // DBTable_CreateBoundHelper
#include "SR_GameServer/Item/InstanceItem.h"         // GameDBJob_Post
#include "SR_GameServer/Transaction.h"          // CLogBuilder
#include "SR_GameServer/Shop/OpenMarketMgr.h"        // COpenMarketMgr::UpdateOpenMarketGoods
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/Object/GObjCOS.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/Skill/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/Skill/SkillData.h"
#include "SR_GameServer/Skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*
#include "BSLib/DB/Database.h"

namespace
{

// The instance table of the player timed jobs (_TIMEDJOB).
const unsigned int TABLE_TIMEDJOB = 0x11;

}  // namespace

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
        CTimedJob* pJob = CreateJob(byCategory, pRecord->GetJobID());
        if (!pJob)
        {
            // BUG(GS-1410): the record stays the current one: the loop asserts and logs it
            // again forever (the server thread hangs on a record of an unknown category).
            BSAssertFail();
            LogPrintf(0x2000001,
                      "\xbf\xc0\xc0\xd7 \xbe\xcb \xbc\xf6 \xbe\xf8\xb4\xc2 TimedJob \xc0\xcc "
                      "\xc0\xd6\xb4\xd9!!! [Job Category: %d]",
                      byCategory);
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
std::set<CTimedJob*>* CTimedJobManager::Start()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->Start();
    return &m_setJobs;
}

// sub_6560C0: the iterator moves on before slot 8 runs; an ended job is removed from the set
// at its old position.
std::set<CTimedJob*>* CTimedJobManager::Update(float fElapsed)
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
    return &m_setJobs;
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

// sub_656500: the vector of kind 7 (+0x84), bound-checked by index like the binary.
void CTimedJobManagerForPC::OnPKStateChanged(int nState)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    for (size_t i = 0; i < vecJobs.size(); ++i)
        vecJobs[i]->OnOwnerStateChanged(7, nState);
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
    if (!PostInsertJob(pInsert, 1))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return FALSE;
    }
    pInsert->OnUnpost();
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// Chunk 43

// sub_656750
CTimedJobManagerForPC::~CTimedJobManagerForPC()
{
}

// 0x6566D0
CTimedJobManagerForPC::CTimedJobManagerForPC()
{
}

// CTimedJobManagerForPC::vf02 (0x6567A0): a record of the _TIMEDJOB table of the shard DB.
void* CTimedJobManagerForPC::CreateRecord()
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(TABLE_TIMEDJOB)->CreateRecord();
}

// CTimedJobManagerForPC::vf03 (0x656930 -> 0x462FF0)
AQ_TimedJob* CTimedJobManagerForPC::CreateInsertJob()
{
    return AQ_TimedJob::Alloc();
}

// CTimedJobManagerForPC::vf04 (0x656800): al is the low byte of the record ID when there is
// none (0), else the post result.
BYTE CTimedJobManagerForPC::DeleteJobRecord(CTimedJob* pJob)
{
    int nID = pJob->GetRecordID();
    if (!nID)
        return (BYTE)nID;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d", pJob->GetRecordID()))
        BSAssertFail();
    return (BYTE)AQ_BrutalQuery::Post(szQuery);
}

// CTimedJobManagerForPC::vf05 (0x6568A0): the owner in ecx, the other character in edx.
void CTimedJobManagerForPC::LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64,
                                    int n68, CGObjChar* pOther, CGItem* pItem,
                                    const void* pParam)
{
    GetSingleton_CLogBuilder()->LogItem(m_pOwner, pOther, byOperation, byFrom, byTo, dw64,
                                        (__int64)n68, pItem, pParam, 0);
}

// CTimedJobManagerForPC::vf06 (0x6568F0)
void CTimedJobManagerForPC::LogChar(BYTE byOperation, DWORD dw10, DWORD dw14,
                                    const char* pszDesc)
{
    GetSingleton_CLogBuilder()->LogChar(pszDesc, (CGObjPC*)m_pOwner, byOperation, dw10, dw14);
}

// CTimedJobManagerForPC::vf07 (0x656880)
CMsg* CTimedJobManagerForPC::AllocMsg(WORD wOpcode)
{
    return m_pOwner->AllocMsgForPeer(wOpcode);
}

// CTimedJobManagerForPC::vf08 (0x656890)
void CTimedJobManagerForPC::SendMsg(CMsg* pMsg)
{
    m_pOwner->SendMsgToPeer(pMsg);
}

// CTimedJobManagerForPC::vf09 (0x656940)
BOOL CTimedJobManagerForPC::PostInsertJob(AQ_TimedJob* pJob, int nArg2)
{
    return GameDBJob_Post(pJob, nArg2);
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

// sub_655BE0. Slot 12 (Start) is tested in the binary; every job class of the rewrite returns
// 1 from it (void here), so the failure branch after it is left out.
int CTimedJobManager::AddJob(int nCategory, int nJobID, int nTimeToKeep, int nData1, int nData2,
                             int nData3, int nData4, int nData5, __int64 nSerial64, int nJID)
{
    CTimedJob* pJob = CreateJob((BYTE)nCategory, nJobID);
    if (!pJob)
        return 0;
    ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(CreateRecord());
    if (!pRecord)
        return 0;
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
    pJob->Start();
    AQ_TimedJob* pInsert = CreateInsertJob();
    if (!pInsert->Init((CGObj*)m_pOwner, pJob) || !PostInsertJob(pInsert, 1))
    {
        pInsert->ReturnToPool();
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

// ---------------------------------------------------------------------------------------------
// CTJ_CharParamKeeper

namespace
{

// The parameter codes of the keeper's map (the record's Data1).
const DWORD CHAR_PARAM_CODE_THP     = 0x00706874;   // 'thp'
const DWORD CHAR_PARAM_CODE_UREP    = 0x70657275;   // 'urep'
const DWORD CHAR_PARAM_CODE_URSP    = 0x70737275;   // 'ursp'
const DWORD CHAR_PARAM_CODE_URES    = 0x73657275;   // 'ures'

// The keeper's messages (through the manager) and its manager events.
const WORD MSG_CHAR_PARAM_STARTED   = 0x325F;
const WORD MSG_CHAR_PARAM_EXPIRED   = 0x3261;
const int CHAR_PARAM_EVENT_STARTED  = 125;
const int CHAR_PARAM_EVENT_EXPIRED  = 127;

void CharParamKeeper_Insert(CTJ_CharParamKeeper::ParamMap& mapParam, DWORD dwCode,
                            DWORD dwIndex, WORD wParamID)
{
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.dwIndex = dwIndex;
    entry.wParamID = wParamID;
    entry.nKind = 0;
    mapParam.insert(std::make_pair(dwCode, entry));     // sub_656A90
}

}  // namespace

// CTJ_CharParamKeeper::vf03
int CTJ_CharParamKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                    ITimedJobCommonData* pRecord, int /*nArg4*/)
{
    if (pMgr && pOwner && pRecord)
    {
        if (CTimedJob::Initialize(pMgr, pOwner, pRecord, 0))
        {
            InitParams();
            return 1;
        }
    }
    else
    {
        LogPrintf(0x2000001, "CTJ_CharParamKeeper::Create() Parameter has NULL Pointer");
        BSAssertFail();
    }
    return 0;
}

// CTJ_CharParamKeeper::vf08
int CTJ_CharParamKeeper::Update(float fElapsed)
{
    DWORD dwNow = (DWORD)time(NULL);
    if (dwNow < (DWORD)GetRecord()->GetTimeToKeep())
    {
        m_f0C = m_f0C + fElapsed;
        return 1;
    }
    return OnExpired() != 1;
}

// CTJ_CharParamKeeper::vf09 (the base's body is reached with a jump)
int CTJ_CharParamKeeper::Slot09()
{
    m_adwActive[0] = 0;
    m_adwActive[1] = 0;
    m_adwActive[2] = 0;
    m_adwActive[3] = 0;
    return CTimedJob::Slot09();
}

// CTJ_CharParamKeeper::vf10
void CTJ_CharParamKeeper::ReturnToPool()
{
    Slot09();
    g_TJCharParamKeeperPool.Free(this);
}

// CTJ_CharParamKeeper::vf11
int CTJ_CharParamKeeper::Slot11()
{
    GetRecord()->SetTimeToKeep((int)time(NULL));
    return 1;
}

// CTJ_CharParamKeeper::vf12: the record values are read in the order Data1, Data2, TimeToKeep,
// job ID; the entry's defaults are slot -1, parameter 0, kind 0.
void CTJ_CharParamKeeper::Start()
{
    int nCode = GetRecord()->GetData1();
    int nValue = GetRecord()->GetData2();
    int nNow = (int)time(NULL);
    int nLeft = GetSecondsLeft(GetRecord()->GetTimeToKeep(), nNow);
    int nJobID = GetRecord()->GetJobID();
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.wParamID = 0;
    entry.nKind = 0;
    entry.dwIndex = (DWORD)-1;
    if (!FindParam(&entry, (DWORD)nCode))
        return;
    SetParam(entry.wParamID, 1, entry.dwIndex, entry.nKind, (float)(DWORD)nValue);
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_CHAR_PARAM_STARTED);
    if (pMsg)
    {
        DWORD dwGameID = ((CGObjChar*)m_pOwner)->GetGameID();
        pMsg->WriteBytes(&dwGameID, 4);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nCode, 4);
        pMsg->WriteBytes(&nValue, 4);
        pMsg->WriteBytes(&nLeft, 4);
        m_pPeer->SendMsg(pMsg);
    }
    // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
    m_pPeer->LogItem(CHAR_PARAM_EVENT_STARTED, 0, 0, (DWORD)nCode, GetRecord()->GetJobID(), NULL,
                     (CGItem*)m_pRecord, NULL);
}

// CTJ_CharParamKeeper::vf15
int CTJ_CharParamKeeper::OnExpired()
{
    int nCode = GetRecord()->GetData1();
    int nValue = GetRecord()->GetData2();
    int nJobID = GetRecord()->GetJobID();
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.wParamID = 0;
    entry.nKind = 0;
    entry.dwIndex = (DWORD)-1;
    if (!FindParam(&entry, (DWORD)nCode))
        return 0;
    SetParam(entry.wParamID, 0, entry.dwIndex, entry.nKind, (float)(DWORD)nValue);
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_CHAR_PARAM_EXPIRED);
    if (pMsg)
    {
        DWORD dwGameID = ((CGObjChar*)m_pOwner)->GetGameID();
        pMsg->WriteBytes(&dwGameID, 4);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nCode, 4);
        m_pPeer->SendMsg(pMsg);
    }
    // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
    m_pPeer->LogItem(CHAR_PARAM_EVENT_EXPIRED, 0, 255, (DWORD)nCode, GetRecord()->GetJobID(), NULL,
                     (CGItem*)m_pRecord, NULL);
    return 1;
}

// sub_6552D0
void CTJ_CharParamKeeper::InitParams()
{
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_THP, 0, 0x3C);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_UREP, 1, 0x100);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_URSP, 2, 0x102);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_URES, 3, 0x102);
    if (m_mapParam.size() != 4)
        BSAssertFail();
}

// sub_6553C0
BOOL CTJ_CharParamKeeper::FindParam(CHAR_PARAM_KEEPER_ENTRY* pEntry, DWORD dwCode)
{
    ParamMap::iterator it = m_mapParam.find(dwCode);
    if (it == m_mapParam.end())
    {
        BSAssertFail();
        return FALSE;
    }
    *pEntry = it->second;
    return TRUE;
}

// sub_655430: the job ID is read before the keeper call.
void CTJ_CharParamKeeper::SetParam(WORD wParamID, BOOL bOn, DWORD dwIndex, int nKind,
                                   float fValue)
{
    if (bOn != (m_adwActive[dwIndex] == 0))
        return;
    m_adwActive[dwIndex] = bOn;
    CParamKeeper* pKeeper = &((CGObjChar*)m_pOwner)->m_Param;
    if (bOn)
        pKeeper->Set(wParamID, nKind, (DWORD)GetRecord()->GetJobID(), fValue);
    else
        pKeeper->Remove(wParamID, (DWORD)GetRecord()->GetJobID());
}

// sub_655490
int CTJ_CharParamKeeper::GetSecondsLeft(int nEnd, int nNow)
{
    CTimeSpan span((LONG)(nEnd - nNow));
    return CTimeSpan(span).GetTotalSeconds();
}

// ---------------------------------------------------------------------------------------------
// CTJ_EnterWorldGroupKeeper

// CTJ_EnterWorldGroupKeeper::vf03: now (time(0)) plus the span of TimeToKeep seconds
// (CTimeSpan::operator+=), as PenaltyKeeper does.
int CTJ_EnterWorldGroupKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                          ITimedJobCommonData* pRecord, int bNew)
{
    int nResult = CTimedJob::Initialize(pMgr, pOwner, pRecord, 0);
    if (!nResult)
        return nResult;
    if ((BYTE)bNew == 1)
    {
        CTimeSpan spanEnd((LONG)time(NULL));
        CTimeSpan spanAdd(0, 0, 0, pRecord->GetTimeToKeep());
        spanEnd += spanAdd;
        pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    }
    return 1;
}

// CTJ_EnterWorldGroupKeeper::vf08
int CTJ_EnterWorldGroupKeeper::Update(float fElapsed)
{
    float fTick = fElapsed + m_f0C;
    m_f0C = fTick;
    if (fTick >= 10.0)
    {
        CDateTime now = CDateTime::GetCurrent();
        CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
        if ((end - now).GetTotalSeconds() <= 0)
            return 0;
        m_f0C = (float)(m_f0C - 10.0);
    }
    return 1;
}

// CTJ_EnterWorldGroupKeeper::vf10
void CTJ_EnterWorldGroupKeeper::ReturnToPool()
{
    Slot09();
    g_TJEnterWorldGroupKeeperPool.Free(this);
}

// CTJ_EnterWorldGroupKeeper::vf12: the seconds are taken before the message, the job ID after.
void CTJ_EnterWorldGroupKeeper::Start()
{
    CDateTime now = CDateTime::GetCurrent();
    CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
    int nLeft = (end - now).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(0x320C);
    if (pMsg)
    {
        int nJobID = GetRecord()->GetJobID();
        BYTE byType = 12;
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nLeft, 4);
        m_pPeer->SendMsg(pMsg);
    }
}

// ---------------------------------------------------------------------------------------------
// CTJ_OpenMarketTicketKeeper (chunk 67; its constructor is in TJ_PenaltyKeeper.cpp)

CChunkAllocatorST<CTJ_OpenMarketTicketKeeper> g_TJOpenMarketTicketKeeperPool(
    NULL, 0, 500, "CTJ_OpenMarketTicketKeeper");

// 0x6554C0 (the ICF thunk of CreateJob's category 11): a job from the pool.
CTimedJob* TJ_OpenMarketTicketKeeper_PoolAlloc()
{
    return g_TJOpenMarketTicketKeeperPool.Alloc();
}

namespace
{

const WORD MSG_OPEN_MARKET_TICKET_START = 0x3530;

const WORD MSG_OPEN_MARKET_TICKET_END   = 0x3532;

const BYTE ITEM_LOG_OPEN_MARKET_TICKET  = 0xA9;

}  // namespace

// sub_655640: the same body as CTJ_CharParamKeeper::GetSecondsLeft (sub_655490).
int CTimedJob::GetRemainSeconds(int nTimeToKeep, int nNow)
{
    CTimeSpan span((LONG)(nTimeToKeep - nNow));
    return CTimeSpan(span).GetTotalSeconds();
}

// CTJ_OpenMarketTicketKeeper::vf03
int CTJ_OpenMarketTicketKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                           ITimedJobCommonData* pRecord, int nArg4)
{
    if (pMgr && pOwner && pRecord)
        return CTimedJob::Initialize(pMgr, pOwner, pRecord, 0) != 0;
    LogPrintf(0x2000001, "CTJ_OpenMarketTicketKeeper::Create() Parameter has NULL Pointer");
    BSAssertFail();
    return 0;
}

// CTJ_OpenMarketTicketKeeper::vf08
int CTJ_OpenMarketTicketKeeper::Update(float fElapsed)
{
    DWORD dwNow = (DWORD)time(NULL);
    if (dwNow < (DWORD)GetRecord()->GetTimeToKeep())
    {
        m_f0C = m_f0C + fElapsed;
        return 1;
    }
    return End() != 1;
}

// CTJ_OpenMarketTicketKeeper::vf10
void CTJ_OpenMarketTicketKeeper::ReturnToPool()
{
    Slot09();
    g_TJOpenMarketTicketKeeperPool.Free(this);
}

// CTJ_OpenMarketTicketKeeper::vf12. eax 1 with a message, else NULL (the caller ignores it).
void CTJ_OpenMarketTicketKeeper::Start()
{
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_OPEN_MARKET_TICKET_START);
    if (!pMsg)
        return;
    int nRemain = CTimedJob::GetRemainSeconds(GetRecord()->GetTimeToKeep(), (int)time(NULL));
    int nJobID = GetRecord()->GetJobID();
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&nRemain, 4);
    m_pPeer->SendMsg(pMsg);
}

// sub_655670
int CTJ_OpenMarketTicketKeeper::End()
{
    if (!m_pOwner)
    {
        BSAssertFail();
        return 0;
    }
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    CGObj* pOwner = (CGObj*)m_pOwner;
    DWORD dwServiceRefID = (DWORD)GetRecord()->GetJobID();
    COpenMarketMgr::UpdateOpenMarketGoods(dwServiceRefID, pOwner->GetJID());
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_OPEN_MARKET_TICKET_END);
    if (pMsg)
    {
        int nJobID = GetRecord()->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        m_pPeer->SendMsg(pMsg);
    }
    else
    {
        BSAssertFail();
    }
    GetSingleton_CLogBuilder()->LogItem((CGObjChar*)m_pOwner, NULL, ITEM_LOG_OPEN_MARKET_TICKET,
                                        0xFF, 0xFF, 0, 0, NULL, m_pRecord, 0);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The pools of the skill, char param and enter world group keepers (LINKGAP pass; their dynamic
// initializers sit in this file's range): no init function, 500 per block, the names from their
// SetName instances 0x658D50 / 0x6597D0 / 0x659AD0.
CChunkAllocatorST<CTJ_SkillKeeper> g_TJSkillKeeperPool(NULL, 0, 500,
    "CTJ_SkillKeeper");                                             // 0xD15A58, initializer 0x657000
CChunkAllocatorST<CTJ_CharParamKeeper> g_TJCharParamKeeperPool(NULL, 0, 500,
    "CTJ_CharParamKeeper");                                         // 0xD15CF8, initializer 0x657FC0
CChunkAllocatorST<CTJ_EnterWorldGroupKeeper> g_TJEnterWorldGroupKeeperPool(NULL, 0, 500,
    "CTJ_EnterWorldGroupKeeper");                                   // 0xD15DB8, initializer 0x658440
