#include "SR_ShardManager/ShardLogJobs.h"

#include <strsafe.h>
#include <time.h>

#include "SR_ShardManager/AQScheduleJobs.h"
#include "SR_ShardManager/AQServerEvent.h"
#include "SR_ShardManager/ServerEvent.h"
#include "SR_ShardManager/ShardExtern.h"

// The texts of _LogServerEvent are built in 0xC00 bytes.
enum
{
    SHARD_LOG_TEXT_SIZE = 0xC00,
};

// The end of every log function: the row goes into the job, the job to the DB task. FALSE (the
// job back to its pool) when the row cannot be built.
BOOL AQ_ServerEventLog::Post(const char* pszDesc, BYTE byType, CServerEvent* pEvent)
{
    std::string strDesc(pszDesc);
    if (!DB_Insert_LogServerEvent(strDesc, byType, this, pEvent->GetID()))
    {
        ReturnToPool();
        return FALSE;
    }
    return g_pMainProcess->SendOverlapJob(this, g_pMainProcess->m_pOverlapProcessTask);
}

// The log functions give the job they took from the pool back when they fail before the row is
// built (missing reference or user, text too long); the original keeps it.

BOOL CServerEvent::LogDetecting()
{
    AQ_ServerEventLog* pJob = AQ_ServerEventLog::Alloc();
    RefServerEvent* pRef;
    if (!pJob || (pRef = m_pRef) == NULL)
    {
        BSAssertFail();
        if (pJob)
            pJob->ReturnToPool();
        return FALSE;
    }

    std::string strKind;
    if (pRef->b4C == 1)
        strKind.assign("KillMonster", 11);
    else if (pRef->b4C == 2)
        strKind.assign("EventCompletion", 15);

    int nProgressCount = GetProgressCount();
    int nAchievementCondition = GetAchievementCondition();
    int nCompletionValue = GetCompletionValue();
    char szDesc[SHARD_LOG_TEXT_SIZE];
    if (StringCchPrintfA(szDesc, SHARD_LOG_TEXT_SIZE,
                         "Detecting[%d]_%s CompletionValue[%d] AchievementCondition[%d] "
                         "ProgressCount[%d]",
                         pRef->dw0C, strKind.c_str(), nCompletionValue, nAchievementCondition,
                         nProgressCount) != S_OK)
    {
        BSAssertFail();
        pJob->ReturnToPool();
        return FALSE;
    }
    return pJob->Post(szDesc, SERVER_EVENT_LOG_DETECTING, this);
}

BOOL CServerEvent::LogCompletion()
{
    AQ_ServerEventLog* pJob = AQ_ServerEventLog::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return FALSE;
    }

    int nProgressCount = GetProgressCount();
    int nAchievementCondition = GetAchievementCondition();
    int nCompletionValue = GetCompletionValue();
    char szDesc[SHARD_LOG_TEXT_SIZE];
    if (StringCchPrintfA(szDesc, SHARD_LOG_TEXT_SIZE,
                         "CompletionValue[%d] AchievementCondition[%d] ProgressCount[%d]",
                         nCompletionValue, nAchievementCondition, nProgressCount) != S_OK)
    {
        BSAssertFail();
        pJob->ReturnToPool();
        return FALSE;
    }
    return pJob->Post(szDesc, SERVER_EVENT_LOG_COMPLETION, this);
}

BOOL CServerEvent::LogReward(DWORD dwJID)
{
    AQ_ServerEventLog* pJob = AQ_ServerEventLog::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return FALSE;
    }

    char szDesc[SHARD_LOG_TEXT_SIZE];
    HRESULT hr;
    if (dwJID == 0)
    {
        RefServerEvent* pRef = m_pRef;
        if (!pRef)
        {
            BSAssertFail();
            pJob->ReturnToPool();
            return FALSE;
        }
        hr = StringCchPrintfA(szDesc, SHARD_LOG_TEXT_SIZE, "By ServerEvent[%d]", pRef->dw0C);
    }
    else
    {
        CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(dwJID);
        if (!pUser)
        {
            BSAssertFail();
            pJob->ReturnToPool();
            return FALSE;
        }
        // The game world context of the user (CUser + 0x1F0): region X / Z bytes, position.
        const GameWorldContext* pContext = &pUser->m_GameWorld;
        hr = StringCchPrintfA(szDesc, SHARD_LOG_TEXT_SIZE,
                              "CharName[%s] RegionXZ[%d,%d] Position[%0.2f, %0.2f, %0.2f]",
                              pUser->GetCharName(), LOBYTE(pContext->m_wRegionID),
                              HIBYTE(pContext->m_wRegionID), (double)pContext->m_fX,
                              (double)pContext->m_fY, (double)pContext->m_fZ);
    }
    if (hr != S_OK)
    {
        BSAssertFail();
        pJob->ReturnToPool();
        return FALSE;
    }
    return pJob->Post(szDesc, SERVER_EVENT_LOG_REWARD, this);
}

void Schedule_InsertLogAsync(std::string strModule, int nServerID, std::string strDefine,
                             DWORD dwScheduleID, std::string strState)
{
    AQ_ScheduleInsertLog* pJob = AQ_ScheduleInsertLog::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return;
    }
    CDateTime dtNow(_time32(NULL));
    if (!DB_Insert_LogSchedule(pJob, strModule, nServerID, strDefine, dwScheduleID, strState,
                               dtNow))
    {
        pJob->ReturnToPool();
        return;
    }
    g_pMainProcess->SendOverlapJob(pJob, g_pMainProcess->m_pOverlapProcessTask);
}
