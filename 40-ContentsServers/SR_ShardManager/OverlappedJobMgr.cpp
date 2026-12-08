#include "OverlappedJobMgr.h"

#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "Transaction.h"


static COverlappedJobMgr s_OverlappedJobMgr;

namespace
{

// COverlappedJobMgr_ValidateAck (0x421ec0): the JID of the answer and the request opcode with
// the answer bit (0x8000). The answer must come from a participant or the requester and match
// the job's opcode; it removes the participant.
int ValidateAck(CMsg* pMsg, transaction* pJob, DWORD* pdwJID)
{
    DWORD dwJID;
    WORD wOpcode;
    pMsg->Read(dwJID);
    pMsg->Read(wOpcode);
    if (!(wOpcode & 0x8000))
        BSAssertFail();
    WORD wRequest = (WORD)((wOpcode & 0x3FFF) | 0x4000);
    if ((!pJob->HasParticipantJID(dwJID) && pJob->m_dwRequesterJID != dwJID) ||
        pJob->m_wOpcode != wRequest)
        return 0;
    *pdwJID = dwJID;
    pJob->RemoveParticipantJID(dwJID);
    return 1;
}

} // namespace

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
    for (std::map<DWORD, transaction*>::iterator it = m_mapJob.begin(); it != m_mapJob.end();
         ++it)
        it->second->Release();
    m_mapJob.clear();
}

void COverlappedJobMgr::Tick()
{
    DWORD dwNow = GetTickCount();
    DWORD dwElapsed = dwNow - m_dwLastTick;
    m_dwLastTick = dwNow;
    float fSeconds = (float)((double)dwElapsed / 1000.0);
    std::map<DWORD, transaction*>::iterator it = m_mapJob.begin();
    while (it != m_mapJob.end())
    {
        transaction* pJob = it->second;
        pJob->m_fElapsed = pJob->m_fElapsed + fSeconds;
        ++it;
        if (pJob->m_fTimeout >= pJob->m_fElapsed)
            continue;
        pJob->OnTimeout();
        pJob->RemovePending();
        if (UnregisterJob(pJob->m_dwJobID) != 1)
            BSAssertFail();
    }
}

int COverlappedJobMgr::OnAuthorizeAck_BC00(DWORD dwJobID, CMsg* pMsg)
{
    if (!pMsg)
    {
        BSAssertFail();
        return 0;
    }
    if (!dwJobID)
    {
        LogPrintf(0x2000001, "dwOverlappedJobID is Zero!! MsgID : 0x%x", pMsg->GetOpcode());
        pMsg->SkipRemaining();
        return 0;
    }
    transaction* pJob = FindJob(dwJobID);
    if (!pJob)
    {
        pMsg->SkipRemaining();
        return 0;
    }
    DWORD dwJID = 0;
    if (ValidateAck(pMsg, pJob, &dwJID) != 1)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Authorizing Overlapped Job Failed!! MSGID[%d] RegisterJID[%d] TARGET[%d] "
                  "DATA1[%d] DATA2[%d]",
                  pJob->m_wOpcode, pJob->m_dwRequesterJID, pJob->m_dwTargetJID,
                  pJob->m_dwData1, pJob->m_dwData2);
        // BUG(SM-462): the job goes back to its pool but stays registered.
        pJob->Release();
        pMsg->SkipRemaining();
        return 0;
    }
    if (!pJob->GetParticipantCount())
        pJob->RemovePending();
    pJob->OnAnswer(pMsg, dwJID);
    if (!pJob->GetParticipantCount())
    {
        // BUG(SM-461): UnregisterJob releases the job a second time.
        pJob->Release();
        UnregisterJob(dwJobID);
    }
    return 1;
}

transaction* COverlappedJobMgr::FindJob(DWORD dwJobID)
{
    std::map<DWORD, transaction*>::iterator it = m_mapJob.find(dwJobID);
    if (it == m_mapJob.end())
        return NULL;
    return it->second;
}

int COverlappedJobMgr::TryRegisterJob(transaction* pJob, CUser* pUser)
{
    if (!pUser || !pJob)
    {
        BSAssertFail();
        return 0;
    }
    if (FindJob(pJob->m_dwJobID) || !pJob->AddPending(pUser))
        return 0;
    m_mapJob.insert(std::make_pair(pJob->m_dwJobID, pJob));
    return 1;
}

int COverlappedJobMgr::StartJob(transaction* pJob, CUser* pUser, CMsg* pMsg)
{
    if (!TryRegisterJob(pJob, pUser))
        return 0;
    return (BYTE)pJob->SendRequest(pMsg);
}

int COverlappedJobMgr::UnregisterJob(DWORD dwJobID)
{
    if (!dwJobID)
        BSAssertFail();
    std::map<DWORD, transaction*>::iterator it = m_mapJob.find(dwJobID);
    if (it == m_mapJob.end())
        return 0;
    transaction* pJob = it->second;
    // BUG(SM-460): the pooled job keeps its ID; the ID pool hands it out again.
    if (pJob->m_dwJobID)
        m_IDPool.Free(pJob->m_dwJobID);
    pJob->Release();
    m_mapJob.erase(it);
    return 1;
}
