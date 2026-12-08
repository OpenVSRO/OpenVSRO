// The detecting notifications of the game servers (ProcessingEvent 0x67e8b0 and
// ProcessingServerEventCompletion 0x67eae0) on the server event manager (ServerEventMgr.h).

#include "ServerEventMgr.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_ShardManager/AdminQuery/AQServerEvent.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/ShardLogJobs.h"

// ProcessingServerEventCompletion (0x67eae0): the progress reached the achievement condition.
// The full rounds go to the completion count, the next condition follows the number of users
// online (unless the reference keeps it fixed), the record is updated and the completion goes
// out now or as a delayed job with the reward.
static BOOL ProcessingServerEventCompletion(CServerEvent* pEvent, CServerEventMgr* pMgr,
                                            DWORD dwUserJID)
{
    pEvent->ApplyCompletionCount();
    RefServerEvent* pRef = pEvent->m_pRef;
    if (!pRef)
    {
        LogPrintf(0x2000001, "ProcessingServerEventCompletion()!!! pRefServerEvent[%d] == NULL",
                  pEvent->GetID());
        BSAssertFail();
        return FALSE;
    }
    if (!pRef->b4D)
    {
        CClientManager* pClientMgr = GetSingleton_CClientManager();
        if (pEvent->SetRequiredValue((int)pClientMgr->m_hmapUserByJID.size()) == -1)
        {
            LogPrintf(0x2000001,
                      "Failed to CalculateAchievementCondition()!!. ServerEventID[%d]",
                      pEvent->GetID());
            return FALSE;
        }
    }
    if (!pEvent->RequestUpdate())
    {
        LogPrintf(0x2000001, "Failed to update ServerEvent[%d]", pEvent->GetID());
        return FALSE;
    }
    if (pRef->b50)
    {
        if (!pMgr->AppendDelayJobForCompletionAndReward(pEvent, dwUserJID))
        {
            LogPrintf(0x2000001,
                      "Failed to AppendDelayJobForCompletionAndReward()!!. ServerEventID[%d]",
                      pEvent->GetID());
            return FALSE;
        }
    }
    else if (!pMgr->NotifyCompletionMsg(pEvent))
    {
        LogPrintf(0x2000001, "Failed to NotifyCompletionMsg()!!. ServerEventID[%d]",
                  pEvent->GetID());
        return FALSE;
    }
    return TRUE;
}

// ProcessingEvent (0x67e8b0): every event that detects dwTarget and has the notified type counts
// dwCount. An event that reaches its condition is completed for dwUserJID, logged, and its new
// completions are notified as type 2 of the event itself (recursively).
// The original is void; OnDetectingNotify returns what is left in eax (the node of the end
// iterator, never zero).
BOOL CServerEventMgr::ProcessingEvent(DWORD dwTarget, BYTE byType, DWORD dwUserJID, DWORD dwCount)
{
    std::pair<CServerEventMgr::DetectingTargetMap::iterator,
              CServerEventMgr::DetectingTargetMap::iterator> range =
        m_mmapDetectingTarget.equal_range(dwTarget);
    for (CServerEventMgr::DetectingTargetMap::iterator it = range.first; it != range.second;
         ++it)
    {
        DWORD dwServerEventID = it->second;
        CServerEventMgr::ServerEventMap::iterator itEvent =
            m_mapServerEvent.find(dwServerEventID);
        CServerEvent* pEvent = NULL;
        if (itEvent != m_mapServerEvent.end())
            pEvent = itEvent->second;
        if (!pEvent)
        {
            LogPrintf(0x2000001, "Not found ServerEvent[%d]. DetectingTargetID[%d]",
                      dwServerEventID, dwTarget);
            BSAssertFail();
            continue;
        }
        CInstanceServerEvent* pRecord = pEvent->m_pRecord;
        if (!pRecord)
        {
            LogPrintf(0x2000001,
                      "Instance data of ServerEvent[%d] is NULL..DetectingServerEvent[%d]. "
                      "You must be debugging!! Right now!!", dwServerEventID, dwTarget);
            BSAssertFail();
            continue;
        }
        if (!pEvent->m_pRef)
        {
            LogPrintf(0x2000001, "ProcessingEvent()!!!! pRefServerEvent[%d] == NULL",
                      pRecord->ID);
            BSAssertFail();
            continue;
        }
        if (byType != pEvent->m_pRef->b4C)
            continue;
        DWORD dwCondition = (DWORD)pRecord->AchievementCondition;
        if ((DWORD)pEvent->AddCurrentValue((int)dwCount) < dwCondition)
            continue;
        int nSyncedCompletion = pEvent->m_nSyncedCompletion;
        if (!ProcessingServerEventCompletion(pEvent, this, dwUserJID))
        {
            LogPrintf(0x2000001,
                      "God...Failed to processing server event completion. ServerEventID[%d]",
                      pEvent->GetID());
            BSAssertFail();
            continue;
        }
        if (!ServerEventLog_LogReward(dwUserJID, pEvent))
            LogPrintf(0x2000001, "Failed to append completion ServerEvent[%d] Log",
                      pEvent->GetID());
        if (!ServerEventLog_LogDetecting(pEvent))
            LogPrintf(0x2000001, "Failed to append start ServerEvent[%d] Log", pEvent->GetID());
        int nCompletion = pEvent->GetCompletionValue();
        ProcessingEvent(pEvent->GetID(), 2, 0, nCompletion - nSyncedCompletion);
    }
    return TRUE;
}
