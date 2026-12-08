#include "ClientNet.h"

#include <string.h>

#include "BSNet/Msg/Msg.h"
#include "ClientProcess.h"
#include "ClientNet/ClientNetBase.inl"

template class CClientNetBase<CClientNetData, CLIENTNET_SHARED>;

// g_pBSNet (0x4cb9fc) is defined by 20-Framework/ClientNet/MassiveMsg.cpp.
CClientNet* g_pClientNet;

// Dynamic initialiser 0x402120, destructor 0x402180.
CLIENTNET_SHARED g_ClientNetShared;
CClientNet g_ClientNet;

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

bool CClientNet::Login(const char* pszID, const char* pszPassword, WORD wShardID, BYTE byFlag)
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
    pMsg->WriteBytes(&byFlag, 1);
    SendMsg(pMsg);

    g_pClientNetData->m_strUserID.assign(pszID, strlen(pszID));
    g_pClientNetData->m_strPassword.assign(pszPassword, strlen(pszPassword));
    g_pClientNetData->m_byLoginFlag = byFlag;
    LString& strID = g_pClientNetData->m_strUserID;
    _strlwr_s((char*)strID.c_str(), strID.size() + 1);
    return true;
}

void CClientNet::GetShared34(DWORD* pdw)
{
    // Two dwords: b34, b35 and the padding, then dw38.
    memcpy(pdw, &g_ClientNetShared.b34, 8);
}

void CClientNet::SetShardListFormat(DWORD dwFormat)
{
    m_dwShardListFormat = dwFormat;
}
