#include "client/ClientNet.h"

#include <string.h>

#include "Common/FeatureFlags.h"
#include "BSNet/Msg.h"
#include "client/ClientProcess.h"
#include "Common/Framework/ClientNetBase.inl"

template class CClientNetBase<CClientNetData, SClientNetShared>;

// g_pBSNet (0x115B0C4) is defined by Common/Framework/MassiveMsg.cpp.
CClientNet* g_pClientNet;               // 0x115B0C0

SClientNetShared g_ClientNetShared;     // 0x115E460
CClientNet g_ClientNet;                 // 0x115E4A8

CClientNet::CClientNet()
{
    g_pClientNet = this;
    g_pClientNetData = new CClientNetData;
}

CClientNet::~CClientNet()
{
    Shutdown();
    if (g_pClientNetData)
        delete g_pClientNetData;
    g_pClientNetData = NULL;
}

bool CClientNet::Login(const char* pszID, const char* pszPassword, WORD wShardID, BYTE)
{
    if (!g_pClientNetData->m_listShards.size())
        return false;
    DWORD dwMode = g_pClientNetData->m_dwStartMode;
    if (dwMode != 2 && dwMode != 3)
        return false;

    CMsg* pMsg = g_pClientNet->AllocMsg(GATEWAY_MSG_LOGIN_REQ, TRUE);
    pMsg->WriteBytes(&g_pClientNetData->m_byLocale, 1);
    *pMsg << pszID;
    *pMsg << pszPassword;
    pMsg->WriteBytes(&wShardID, 2);
    SendMsg(pMsg);

    g_pClientNetData->m_strUserID.assign(pszID, strlen(pszID));
    g_pClientNetData->m_strPassword.assign(pszPassword, strlen(pszPassword));
    ClientNetString& strID = g_pClientNetData->m_strUserID;
    _strlwr_s((char*)strID.c_str(), strID.size() + 1);
    return true;
}

void CClientNet::GetServerNotice(SServerNotice* pNotice)
{
    // Two dwords: b34, b35 and the padding, then dw38.
    memcpy(pNotice, &g_ClientNetShared.b34, sizeof(SServerNotice));
}

#if IBUV_ENABLED
int CClientNet::SendStringRequest(const ClientNetString* pstr)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(GATEWAY_MSG_STRING_REQ);
    *pMsg << pstr->c_str();
    int nResult = g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
    return nResult;
}
#endif

void CClientNet::SetShardListFormat(DWORD dwFormat)
{
    m_dwShardListFormat = dwFormat;
}
