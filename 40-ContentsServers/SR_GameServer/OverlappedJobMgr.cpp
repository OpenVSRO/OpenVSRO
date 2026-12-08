#include "OverlappedJobMgr.h"

#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "Transaction.h"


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
    // BUG(GS-312): nothing links the transactions (the auto link flag of
    // CClassLink<transaction> is never set), so the list is empty and no job ever times out.
    for (CClassLink<transaction>* pLink = CClassLink<transaction>::IterFirst(); pLink;
         pLink = CClassLink<transaction>::IterNext())
    {
        transaction* pJob = transaction::FromLink(pLink);
        pJob->m_fElapsed += fSeconds;
        if (pJob->m_fTimeout < pJob->m_fElapsed)
        {
            pJob->OnTimeout();
            pJob->Unlock();
            if (!Remove(pJob->m_dwOwnerID))
            {
                LogPrintf(0x2000000,
                          "dangling overlap trs obj detected! will be removed. dump is...");
                pJob->Dump();
                delete pJob;
            }
        }
    }
}

BOOL COverlappedJobMgr::OnJobResult(DWORD dwJobID, CMsg* pMsg)
{
    if (!dwJobID)
        BSAssertFail();
    transaction* pJob = Find(dwJobID, 1);
    if (!pJob)
    {
        pMsg->SkipRemaining();
        return FALSE;
    }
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
