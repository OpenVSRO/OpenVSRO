#include "client/ClientProcess.h"

#include "Common/FeatureFlags.h"
#include <mmsystem.h>
#include <stdlib.h>

#include "BSNet/Msg.h"
#include "client/ClientNet.h"
#include "client/ClientNetData.h"
#include "Common/Framework/ClientProcessBase.inl"

using ServerFramework::CMassiveMsg;

template class CClientProcessBase<CClientProcess, CClientNetData>;

BS_IMPLEMENT_DYNCREATE(CClientProcess, &CServiceObject::classCServiceObject)

#if IBUV_ENABLED
BYTE g_byConfirmCodeType = 0;                       // 0x0115E49C
WORD g_wConfirmCodeSize = 0;                        // 0x0115E49E
SConfirmCodeImageView* g_pConfirmCodeImage = NULL;  // 0x0115E4A0
#endif

CClientProcess::CClientProcess()
{
}

CClientProcess::~CClientProcess()
{
}

int CClientProcess::SignalStop()
{
    timeKillEvent(m_uTimerID);
    return 1;
}

void CClientProcess::RegisterOwnHandlers()
{
#if IBUV_ENABLED
    m_aHandler[GATEWAY_MSG_CONFIRM_CODE]     = &CClientProcess::OnMsg_2322;
    m_aHandler[GATEWAY_MSG_CONFIRM_CODE_ACK] = &CClientProcess::OnMsg_A323;
#endif
    m_aHandler[CLIENT_MSG_PEER_SETUP]        = &CClientProcess::OnMsg_2012;
    m_aHandler[CLIENT_MSG_PEER_JOINED]       = &CClientProcess::OnMsg_200E;
    m_aHandler[CLIENT_MSG_PEER_LEFT]         = &CClientProcess::OnMsg_200F;
    m_aHandler[CLIENT_MSG_PEER_HELLO]        = &CClientProcess::OnMsg_2013;
}

void CClientProcess::ReadLoginGrantTail(CMsg*)
{
}

WPARAM CClientProcess::ReadLoginError1(CMsg* pMsg)
{
    DWORD dwLow;
    DWORD dwHigh;
    *pMsg >> dwLow >> dwHigh;
    return MAKELONG(LOWORD(dwLow), LOWORD(dwHigh));
}

#if IBUV_ENABLED
// The confirmation-code picture: the old one is dropped first.
void CClientProcess::OnMsg_2322(CMsg* pMsg, CMassiveMsg*)
{
    if (g_pConfirmCodeImage)
        free(g_pConfirmCodeImage);  // operator new is malloc in this CRT
    g_byConfirmCodeType = 0;
    g_wConfirmCodeSize = 0;
    g_pConfirmCodeImage = NULL;
    ReadConfirmCodeImage(pMsg);
    Notify(CLIENT_WM_CONFIRM_CODE, 0, 0);
}

// {BYTE result}, result 2 with two DWORDs whose low words go to wParam.
void CClientProcess::OnMsg_A323(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    WPARAM wParam = 0;
    if (byResult == 2)
    {
        DWORD dwLow;
        DWORD dwHigh;
        *pMsg >> dwLow >> dwHigh;
        wParam = MAKELONG(LOWORD(dwLow), LOWORD(dwHigh));
    }
    Notify(CLIENT_WM_CONFIRM_CODE_RESULT, wParam, byResult);
}
#endif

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
        SClientFarm* pFarm = new SClientFarm;
        *pMsg >> pFarm->byID >> pFarm->strName;
        pData->m_listFarms.push_back(pFarm);
        *pMsg >> byMore;
    }

    *pMsg >> byMore;
    while (byMore == 1)
    {
        SShardInfo* pShard = new SShardInfo;
        *pMsg >> pShard->wShardId >> pShard->strName >> pShard->wCurrentUsers
              >> pShard->wMaxUsers >> pShard->bOperating;
        if (dwFormat == 1 || dwFormat == 4)
            *pMsg >> pShard->byFarmId;
        pData->m_listShards.push_back(pShard);
        *pMsg >> byMore;
    }
}

#if IBUV_ENABLED
void ReadConfirmCodeImage(CMsg* pMsg)
{
    *pMsg >> g_byConfirmCodeType >> g_wConfirmCodeSize;
    if (g_pConfirmCodeImage)
        free(g_pConfirmCodeImage);  // operator new is malloc in this CRT
    g_pConfirmCodeImage = static_cast<SConfirmCodeImageView*>(operator new(g_wConfirmCodeSize));
    pMsg->ReadBytes(g_pConfirmCodeImage, g_wConfirmCodeSize);
}
#endif
