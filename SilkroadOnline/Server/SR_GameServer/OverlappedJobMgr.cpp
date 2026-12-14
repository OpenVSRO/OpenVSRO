#include "SR_GameServer/OverlappedJobMgr.h"

#include <vector>

#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/Transaction.h"


COverlappedJobMgr::COverlappedJobMgr()
{
    m_dwLastTick = GetTickCount();
}

COverlappedJobMgr::~COverlappedJobMgr()
{
    DestroyAllJobs();
}

void COverlappedJobMgr::DestroyAllJobs()
{
    for (JobMap::iterator it = m_mapJob.begin(); it != m_mapJob.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapJob.clear();
}

void COverlappedJobMgr::Update()
{
    DWORD dwNow = GetTickCount();
    DWORD dwElapsed = dwNow - m_dwLastTick;
    m_dwLastTick = dwNow;
    float fSeconds = (float)(dwElapsed / 1000.0);
    // Only registered jobs belong to this manager. Detach expired jobs before callbacks
    // can remove owners, start other transactions or invalidate map iterators.
    std::vector<transaction*> expired;
    for (JobMap::iterator it = m_mapJob.begin(); it != m_mapJob.end(); )
    {
        transaction* pJob = it->second;
        pJob->m_fElapsed += fSeconds;
        if (pJob->m_fTimeout < pJob->m_fElapsed)
        {
            expired.push_back(pJob);
            m_mapJob.erase(it++);
        }
        else
            ++it;
    }
    for (size_t i = 0; i < expired.size(); ++i)
    {
        transaction* pJob = expired[i];
        pJob->OnTimeout();
        pJob->Unlock();
        delete pJob;
    }
}

BOOL COverlappedJobMgr::OnJobResult(DWORD dwJobID, CMsg* pMsg)
{
    if (!dwJobID)
        BSAssertFail();
    // A delayed reply for another job type must not consume the new owner's job.
    transaction* pJob = Find(dwJobID, 0);
    if (!pJob || pMsg->GetOpcode() != pJob->m_wOpcode)
    {
        pMsg->SkipRemaining();
        return FALSE;
    }
    Find(dwJobID, 1);
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == 1)
    {
        pJob->OnSuccess(pMsg);
    }
    else
    {
        WORD wError;
        *pMsg >> wError;
        pJob->OnFailure(wError);
    }
    pJob->Unlock();
    delete pJob;
    return TRUE;
}

transaction* COverlappedJobMgr::Find(DWORD dwID, int bErase)
{
    JobMap::iterator it = m_mapJob.find(dwID);
    if (it == m_mapJob.end())
        return NULL;
    if (bErase == 1)
    {
        transaction* pJob = it->second;
        m_mapJob.erase(it);
        return pJob;
    }
    return it->second;
}

BOOL COverlappedJobMgr::Register(transaction* pJob)
{
    if (Find(pJob->m_dwOwnerID, 0))
        return FALSE;
    m_mapJob.insert(JobMap::value_type(pJob->m_dwOwnerID, pJob));
    return TRUE;
}

int COverlappedJobMgr::Start(transaction* pJob)
{
    if (!Register(pJob))
        return 0;
    int nResult = pJob->Request();
    if (nResult == 1)
        pJob->Lock();
    else
        Find(pJob->m_dwOwnerID, 1); // Caller handles failure and deletes the job.
    return nResult;
}

BOOL COverlappedJobMgr::Remove(DWORD dwID)
{
    if (!dwID)
        BSAssertFail();
    JobMap::iterator it = m_mapJob.find(dwID);
    if (it == m_mapJob.end())
        return FALSE;
    if (it->second)
        delete it->second;
    m_mapJob.erase(it);
    return TRUE;
}
