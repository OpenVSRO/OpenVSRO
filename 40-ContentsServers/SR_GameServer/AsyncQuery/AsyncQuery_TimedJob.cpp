#include "AsyncQuery_TimedJob.h"

#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/TimedJob/TJ_PenaltyKeeper.h"
#include "SR_GameServer/Object/GObjPC.h"

AQ_JOB_POOL(AQ_TimedJob);

AQ_JOB_POOL_EX(AQ_TimedJobForPet, AQ_TimedJob);

// ---------------------------------------------------------------------------------------------
// AQ_TimedJob

AQ_TimedJob::AQ_TimedJob()
{
    m_nType = AQ_TYPE_TIMED_JOB;
    m_dwJID = 0;
    m_nResult = 0;
    m_pTimedJob = NULL;
}

void AQ_TimedJob::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_nResult = 0;
    m_pTimedJob = NULL;
    m_strQuery.clear();
}

BOOL AQ_TimedJob::Init(CGObj* pObj, CTimedJob* pTimedJob)
{
    if (!GObj_Cast(pObj)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!((CGObjPC*)pObj)->GetCharID64() || !pTimedJob || !pTimedJob->GetRecord() ||
        pTimedJob->GetRecordID())
    {
        BSAssertFail();
        return FALSE;
    }
    InitOwner();
    if (!pTimedJob->BuildInsertQuery(&m_strQuery))
        return FALSE;
    m_dwJID = GObj_Cast((CGObjPC*)pObj)->GetJID();
    m_pTimedJob = pTimedJob;
    m_dwReleaseIfNoPC = 0;
    return TRUE;
}

bool AQ_TimedJob::Execute()
{
    if (!m_dwJID || !m_strQuery.size())
        return false;
    InterlockedIncrement(&g_lQueryCount);
    m_nResult = 0;
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 3, &m_nResult);
    if ((nResult & ~1) == 0)
        return *(int*)&m_nResult > 0;
    LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

bool AQ_TimedJob::OnComplete()
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        pPC->OnAsyncQueryResult((DWORD)this, TRUE);
    else if (m_dwReleaseIfNoPC == 1)
        m_pTimedJob->ReturnToPool();
    return true;
}

bool AQ_TimedJob::OnFail()
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        pPC->OnAsyncQueryResult((DWORD)this, FALSE);
    else if (m_dwReleaseIfNoPC == 1)
        m_pTimedJob->ReturnToPool();
    return true;
}

void AQ_TimedJob::OnPost()
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        ((CGObjChar*)pPC)->SetAsyncQueryPending(1);
}

void AQ_TimedJob::OnUnpost()
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        ((CGObjChar*)pPC)->SetAsyncQueryPending(0);
}
