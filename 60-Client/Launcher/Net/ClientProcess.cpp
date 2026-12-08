#include "ClientProcess.h"

#include <mmsystem.h>

#include "BSNet/Msg/Msg.h"
#include "ClientNet.h"
#include "ClientNetData.h"
#include "ClientNet/ClientProcessBase.inl"

using ServerFramework::CMassiveMsg;

template class CClientProcessBase<CClientProcess, CClientNetData>;

BS_IMPLEMENT_DYNCREATE(CClientProcess, &CServiceObject::classCServiceObject)

CClientProcess::CClientProcess()
{
}

CClientProcess::~CClientProcess()
{
}

int CClientProcess::SignalStop()
{
    return (int)timeKillEvent(m_uTimerID);
}

void CClientProcess::RegisterOwnHandlers()
{
    m_aHandler[CLIENT_MSG_PEER_SETUP]  = &CClientProcess::OnMsg_2012;
    m_aHandler[CLIENT_MSG_PEER_JOINED] = &CClientProcess::OnMsg_200E;
    m_aHandler[CLIENT_MSG_PEER_LEFT]   = &CClientProcess::OnMsg_200F;
    m_aHandler[CLIENT_MSG_PEER_HELLO]  = &CClientProcess::OnMsg_2013;
}

void CClientProcess::ReadLoginGrantTail(CMsg* pMsg)
{
    *pMsg >> g_pClientNetData->m_byLoginFlag;
}

WPARAM CClientProcess::ReadLoginError1(CMsg*)
{
    return 0;
}

void CClientProcess::OnMsg_2012(CMsg* pMsg, CMassiveMsg*)
{
    OnPeerSetup(pMsg);
}

void CClientProcess::OnMsg_200E(CMsg* pMsg, CMassiveMsg*)
{
    OnPeerJoined(pMsg);
}

void CClientProcess::OnMsg_200F(CMsg* pMsg, CMassiveMsg*)
{
    OnPeerLeft(pMsg);
}

void CClientProcess::OnMsg_2013(CMsg* pMsg, CMassiveMsg*)
{
    OnPeerHello(pMsg);
}

void ReadShardList(CMsg* pMsg, DWORD dwFormat)
{
    CClientNetData* pData = g_pClientNetData;
    if (pData->m_listFarms.size())
    {
        for (ClientFarmList::iterator it = pData->m_listFarms.begin();
             it != pData->m_listFarms.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        pData->m_listFarms.clear();
    }
    if (pData->m_listShards.size())
    {
        for (ClientShardList::iterator it = pData->m_listShards.begin();
             it != pData->m_listShards.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        pData->m_listShards.clear();
    }

    BYTE byMore;
    *pMsg >> byMore;
    while (byMore == 1)
    {
        CLIENT_FARM* pFarm = new CLIENT_FARM;
        *pMsg >> pFarm->byID >> pFarm->strName;
        pData->m_listFarms.push_back(pFarm);
        *pMsg >> byMore;
    }

    *pMsg >> byMore;
    while (byMore == 1)
    {
        CLIENT_SHARD* pShard = new CLIENT_SHARD;
        *pMsg >> pShard->wID >> pShard->strName >> pShard->wCurUsers >> pShard->wMaxUsers
              >> pShard->byStatus;
        if (dwFormat == 1 || dwFormat == 4)
            *pMsg >> pShard->byFarmID;
        pData->m_listShards.push_back(pShard);
        *pMsg >> byMore;
    }
}
