#include "CallUserMgr.h"

#include <string>

#include "BSNet/IBSNet.h"
#include "SR_ShardManager/ClientManager.h"
#include "SR_ShardManager/MainProcess.h"
#include "SR_ShardManager/OverlappedJobMgr.h"
#include "SR_ShardManager/Transaction.h"
#include "SR_ShardManager/Guild/Guild.h"
#include "Messenger.h"
#include "SR_ShardManager/GameWorld/GameWorld.h"

extern IBSNet* g_pBSNet;


static CCallUserMgr s_CallUserMgr;

namespace
{

enum
{
    CALLUSER_MESSENGER      = 0x702E,
    CALLUSER_GUILD          = 0x7030,
    CALLUSER_ONE            = 0x751A,

    CALLUSER_ERR_NO_USER    = 2,
    CALLUSER_ERR_NOT_IN_GAME = 3,
    CALLUSER_ERR_START      = 0x402,
    CALLUSER_ERR_PENDING    = 0x1C3A,
    CALLUSER_ERR_NO_GUILD   = 0x4C0D,
    CALLUSER_ERR_MESSENGER  = 0x6407,

    SHARD_MSG_CALLUSER_RESULT = 0x3833,
};

template <class T>
T* Asserted(T* p)
{
    if (!p)
        BSAssertFail();
    return p;
}

// The caller's position of the request into the job (0x41a530 reads the 12-byte position as
// one block).
void ReadCallerPosition(trs_calluser_job* pJob, CMsg* pMsg)
{
    pMsg->Read(*(DWORD*)&pJob->m_wWorldID);
    pMsg->Read(pJob->m_wRegionID);
    pMsg->Read(pJob->m_Pos);
    pMsg->Read(pJob->m_dw50);
}

} // namespace

CCallUserMgr::CCallUserMgr()
{
}

CCallUserMgr::~CCallUserMgr()
{
}

WORD CCallUserMgr::CheckUserState(CUser* pUser, WORD wOpcode)
{
    if (!pUser)
        return CALLUSER_ERR_NO_USER;
    if (pUser->GetState() != USER_STATE_IN_GAME)
        return CALLUSER_ERR_NOT_IN_GAME;
    switch (wOpcode)
    {
    case CALLUSER_MESSENGER:
        if (!Asserted(g_pMessengerMgr)->FindMessenger(pUser->m_LoginInfo.dwJID))
            return CALLUSER_ERR_MESSENGER;
        return 1;
    case CALLUSER_GUILD:
        if (!pUser->m_dwGuildID)
            return CALLUSER_ERR_NO_GUILD;
        return 1;
    case CALLUSER_ONE:
        return 1;
    default:
        BSAssertFail();
        return CALLUSER_ERR_NO_USER;
    }
}

WORD CCallUserMgr::OnCallUserRequest(DWORD dwJID, WORD wOpcode, CMsg* pMsg)
{
    switch (wOpcode)
    {
    case CALLUSER_MESSENGER:
        return 1;

    case CALLUSER_GUILD:
    {
        CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(dwJID);
        WORD wResult = CheckUserState(pUser, wOpcode);
        if (wResult != 1)
            return wResult;
        trs_calluser_job* pJob = trs_calluser_job::Alloc();
        if (!pJob)
        {
            BSAssertFail();
            return CALLUSER_ERR_START;
        }
        pJob->Init(dwJID, wOpcode, 0, 180.0f, 0, 0);
        ReadCallerPosition(pJob, pMsg);
        pMsg->WriteBytes(&pJob->m_dw50, 4);
        Asserted(g_pGuildManager)->BroadcastToGuild(pUser->m_dwGuildID, pJob);
        if (!GetSingleton_COverlappedJobMgr()->StartJob(pJob, pUser, pMsg))
        {
            pJob->Release();
            return CALLUSER_ERR_START;
        }
        return 1;
    }

    case CALLUSER_ONE:
    {
        DWORD dwTargetJID = 0;
        pMsg->Read(dwTargetJID);
        CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(dwJID);
        CUser* pTarget = GetSingleton_CClientManager()->FindUserByJID(dwTargetJID);
        WORD wResult = CheckUserState(pUser, wOpcode);
        if (wResult != 1)
            return wResult;
        wResult = CheckUserState(pTarget, wOpcode);
        if (wResult != 1)
            return wResult;
        trs_calluser_job* pJob = trs_calluser_job::Alloc();
        if (!pJob)
        {
            BSAssertFail();
            return CALLUSER_ERR_START;
        }
        pJob->Init(dwJID, wOpcode, dwTargetJID, 20.0f, 0, 0);
        ReadCallerPosition(pJob, pMsg);
        pMsg->WriteBytes(&pJob->m_wWorldID, 4);
        pMsg->WriteBytes(&pJob->m_dw50, 4);
        std::string strName(pUser->m_LoginInfo.strCharName.c_str());
        Msg_WriteString(pMsg, strName.c_str());
        BYTE byLayer = 0;
        CGameWorld* pWorld = Asserted(g_pGameWorldMgr)->FindWorld(pJob->m_wWorldID);
        if (pWorld)
        {
            GameWorldLayer* pLayer = pWorld->LayerAt(pJob->m_wLayerID);
            if (pLayer)
                byLayer = (BYTE)pLayer->m_mapMember.size();
        }
        pMsg->WriteBytes(&byLayer, 1);
        pJob->AddParticipantJID(dwTargetJID);
        if (pUser->HasPendingJob(wOpcode) == 1)
        {
            pJob->Release();
            return CALLUSER_ERR_PENDING;
        }
        if (!GetSingleton_COverlappedJobMgr()->StartJob(pJob, pUser, pMsg))
        {
            pJob->Release();
            return CALLUSER_ERR_START;
        }
        return 1;
    }

    default:
        BSAssertFail();
        return 1;
    }
}

void CCallUserMgr::OnCallUserResult(DWORD dwAnswerJID, trs_calluser_job* pJob, BYTE byAnswer)
{
    CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(dwAnswerJID);
    if (!pUser || byAnswer != 1)
        return;
    CMsg* pMsg;
    if (pJob->m_wOpcode == CALLUSER_GUILD)
    {
        pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(SHARD_MSG_CALLUSER_RESULT);
        BYTE byType = 1;
        pMsg->WriteBytes(&byType, 1);
    }
    else if (pJob->m_wOpcode == CALLUSER_ONE)
    {
        BYTE byResult = 2;
        CGameWorld* pWorld = Asserted(g_pGameWorldMgr)->FindWorld(pJob->m_wWorldID);
        if (pWorld)
            byResult = pWorld->CheckLayerCapacity(pJob->m_wLayerID, pUser);
        pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(SHARD_MSG_CALLUSER_RESULT);
        BYTE byType = 4;
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&byResult, 1);
    }
    else
    {
        return;
    }
    pMsg->WriteBytes(&dwAnswerJID, 4);
    pMsg->WriteBytes(&pJob->m_wWorldID, 4);
    pMsg->WriteBytes(&pJob->m_wRegionID, 2);
    pMsg->WriteBytes(&pJob->m_Pos, 12);
    pMsg->WriteBytes(&pJob->m_dw50, 4);
    g_pBSNet->SendMsg(pUser->m_LoginInfo.dwGameServerSession, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
}
