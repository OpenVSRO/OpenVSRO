#include "GMCallManager.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "CAS.h"
#include "CASUtil.h"
#include "GMCallDlg.h"

using namespace ServerFramework;

// The operations of 0x7416 / 0xB416.
enum
{
    CAS_GMCALL_INVITE   = 0,
    CAS_GMCALL_CLOSE    = 1,
    CAS_GMCALL_CHAT     = 2,
};

// The events of 0x3417.
enum
{
    CAS_GMCALL_ACCEPTED         = 0,
    CAS_GMCALL_DENIED           = 1,
    CAS_GMCALL_CLOSED_BY_USER   = 2,
    CAS_GMCALL_USER_CHAT        = 3,
};

CGMCallManager* CGMCallManagerRegistration::s_pInstance = NULL;    // 0x101143E0

static CGMCallManager g_GMCallManager;                  // 0x10114238

CGMCallManagerRegistration::CGMCallManagerRegistration()
{
    s_pInstance = static_cast<CGMCallManager*>(this);
}

CGMCallManagerRegistration::~CGMCallManagerRegistration()
{
    s_pInstance = NULL;
}

// 0x10005190
CGMCallManager::CGMCallManager()
{
}

// 0x10005260
CGMCallManager::~CGMCallManager()
{
    Clear();
}

// 0x10002170
CGMCallManager* CGMCallManager::GetInstance()
{
    return s_pInstance;
}

// 0x100052F0
void CGMCallManager::Clear()
{
    GMCallDlgMap::iterator it = m_mapWaiting.begin();
    while (it != m_mapWaiting.end())
    {
        delete it->second;
        it = m_mapWaiting.erase(it);
    }
    m_mapWaiting.clear();
    for (it = m_mapSession.begin(); it != m_mapSession.end(); ++it)
        delete it->second;
    m_mapSession.clear();
}

// 0x10005570
CGMCallDlg* CGMCallManager::Find(DWORD dwSessionID)
{
    GMCallDlgMap::iterator it = m_mapSession.find(dwSessionID);
    if (it == m_mapSession.end())
        return NULL;
    return it->second;
}

// 0x100055C0
void CGMCallManager::Close(DWORD dwSessionID)
{
    GMCallDlgMap::iterator it = m_mapSession.find(dwSessionID);
    if (it != m_mapSession.end())
        it->second->OnSessionClosed();
}

// 0x10005610
void CGMCallManager::Remove(DWORD dwSessionID)
{
    GMCallDlgMap::iterator it = m_mapSession.find(dwSessionID);
    if (it == m_mapSession.end())
        return;
    delete it->second;
    m_mapSession.erase(it);
}

// 0x100058A0
bool CGMCallManager::Invite(const std::string& strCharName, WORD wShardID, HINSTANCE hInstance,
                            DWORD dwCASSerial, DWORD dwJID)
{
    if (!AddWaiting(hInstance, dwCASSerial, wShardID, strCharName, dwJID))
        return false;
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_GMCALL_REQ);
    BYTE byOperation = CAS_GMCALL_INVITE;
    *pMsg << byOperation;
    *pMsg << dwJID;
    g_pSMNet->SendMsg(pMsg);
    return true;
}

// 0x10005920
bool CGMCallManager::AddWaiting(HINSTANCE hInstance, DWORD dwCASSerial, WORD wShardID,
                                const std::string& strCharName, DWORD dwJID)
{
    if (m_mapWaiting.find(dwJID) != m_mapWaiting.end())
    {
        SMLog(SM_LOG_WARNING, "Session already exists in waiting list");
        return false;
    }
    CGMCallDlg* pDlg = new CGMCallDlg;
    pDlg->m_wShardID = wShardID;
    pDlg->m_hDlgInstance = hInstance;
    pDlg->m_dwJID = dwJID;
    pDlg->m_strCharName.assign(strCharName, 0, std::string::npos);
    pDlg->m_dwCASSerial = dwCASSerial;
    m_mapWaiting.insert(std::make_pair(dwJID, pDlg));
    return true;
}

// 0x10005480
void CGMCallManager::LogFailure(BYTE byOperation)
{
    std::string strText;
    if (byOperation == CAS_GMCALL_INVITE)
        strText.assign("CAS- Failed to invite user", 0x1A);
    else if (byOperation == CAS_GMCALL_CLOSE)
        strText.assign("CAS- Failed to close session", 0x1C);
    else if (byOperation == CAS_GMCALL_CHAT)
        strText.assign("CAS- Failed to send chatting message", 0x24);
    else
        strText.assign("CAS- Unknown Operation!", 0x17);
    // The text (a constant without "%") is the format string of the log line.
    SMLog(SM_LOG_FATAL, strText.c_str());
}

// 0x10005680
void CGMCallManager::SaveChatLog(CGMCallDlg* pDlg)
{
    if (!pDlg)
    {
        SMLog(SM_LOG_WARNING, "GMCall Not Exists!");
        return;
    }
    std::string strChat;
    for (size_t i = 0; i < pDlg->m_vecChatLine.size(); ++i)
    {
        const std::string& strLine = pDlg->m_vecChatLine[i];
        if (strLine.size() + strChat.size() > CAS_CHAT_LOG_LEN)
            break;
        strChat.append(strLine, 0, std::string::npos);
    }
    CMassiveMsg* pMassive = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMassive->SetOpcode(CAS_OP_SAVE_CHAT_LOG_REQ);
    DWORD dwCASSerial = pDlg->m_dwCASSerial;
    DWORD dwShardID = pDlg->m_wShardID;
    pMassive->Write(&dwCASSerial, 4);
    pMassive->Write(&dwShardID, 2);
    pMassive->WriteString(pDlg->m_strCharName.c_str());
    pMassive->WriteString(strChat.c_str());
    pMassive->SendTo(g_pSMNet->GetDivisionManagerSessionID(), FALSE);
}

// 0x10005A50
void CGMCallManager::OnSaveChatLogAck(CMassiveMsg* pMassive)
{
    std::string strCharName;
    BYTE byResult;
    WORD wShardID;
    pMassive->Read(&byResult, 1);
    pMassive->Read(&wShardID, 2);
    ReadMassiveString(pMassive, strCharName);
    std::string strShard = CAS_GetShardName(wShardID);
    if (byResult == CAS_RESULT_FAIL)
    {
        SMLog(SM_LOG_WARNING, "GMCallChatLog with [%s, %s] Failed", strShard.c_str(),
              strCharName.c_str());
    }
    else
    {
        SMLog(SM_LOG_NOTIFY, "GMCallChatLog with [%s, %s] Succeeded", strShard.c_str(),
              strCharName.c_str());
    }
}

// 0x10005BF0
void CGMCallManager::OnGMCallAck(CMsg* pMsg)
{
    BYTE byOperation;
    BYTE byResult;
    *pMsg >> byOperation;
    *pMsg >> byResult;
    if (byResult == CAS_RESULT_FAIL)
    {
        LogFailure(byOperation);
        if (byOperation != CAS_GMCALL_INVITE)
            return;
        // The invitation failed: the waiting dialog goes.
        DWORD dwJID;
        *pMsg >> dwJID;
        GMCallDlgMap::iterator it = m_mapWaiting.find(dwJID);
        if (it == m_mapWaiting.end())
            return;
        delete it->second;
        m_mapWaiting.erase(it);
        return;
    }

    switch (byOperation)
    {
    case CAS_GMCALL_INVITE:
        {
            // {DWORD JID, DWORD session}: the dialog is registered and opens.
            DWORD dwJID;
            DWORD dwSessionID;
            *pMsg >> dwJID;
            *pMsg >> dwSessionID;
            GMCallDlgMap::iterator it = m_mapWaiting.find(dwJID);
            if (it == m_mapWaiting.end())
            {
                SMLog(SM_LOG_WARNING, "Cannot find session in wait list");
                return;
            }
            CGMCallDlg* pDlg = it->second;
            m_mapWaiting.erase(it);
            pDlg->m_dwSessionID = dwSessionID;
            pDlg->Create();
            m_mapSession.insert(std::make_pair(dwSessionID, pDlg));
            SMLog(SM_LOG_NOTIFY, "GMCall[%u] registered", dwSessionID);
        }
        break;
    case CAS_GMCALL_CLOSE:
        {
            DWORD dwSessionID;
            *pMsg >> dwSessionID;
            CGMCallDlg* pDlg = Find(dwSessionID);
            if (!pDlg)
            {
                SMLog(SM_LOG_WARNING, "GMCall Session[%u] does not exist", dwSessionID);
                return;
            }
            SaveChatLog(pDlg);
            Close(dwSessionID);
        }
        break;
    case CAS_GMCALL_CHAT:
        {
            // The GM's own line comes back.
            std::string strText;
            DWORD dwSessionID;
            *pMsg >> dwSessionID;
            *pMsg >> strText;
            CGMCallDlg* pDlg = Find(dwSessionID);
            if (pDlg)
                pDlg->AddChat(true, strText);
        }
        break;
    }
}

// 0x10005F00
void CGMCallManager::OnGMCallNotify(CMsg* pMsg)
{
    BYTE byEvent;
    DWORD dwSessionID;
    *pMsg >> byEvent;
    *pMsg >> dwSessionID;
    CGMCallDlg* pDlg = Find(dwSessionID);
    if (!pDlg)
    {
        SMLog(SM_LOG_WARNING, "GMCall Session[%u] does not exist", dwSessionID);
        return;
    }
    switch (byEvent)
    {
    case CAS_GMCALL_ACCEPTED:
        SMLog(SM_LOG_NOTIFY, "GMCall[%d] Accepted", dwSessionID);
        pDlg->EnableChat();
        break;
    case CAS_GMCALL_DENIED:
        SMLog(SM_LOG_NOTIFY, "GMCall[%d] Denied", dwSessionID);
        Close(dwSessionID);
        break;
    case CAS_GMCALL_CLOSED_BY_USER:
        SMLog(SM_LOG_NOTIFY, "GMCall[%d] Closed by User", dwSessionID);
        SaveChatLog(pDlg);
        Close(dwSessionID);
        break;
    case CAS_GMCALL_USER_CHAT:
        {
            std::string strText;
            *pMsg >> strText;
            pDlg->AddChat(false, strText);
        }
        break;
    }
}
