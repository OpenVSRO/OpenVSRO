#include "CASChat.h"

#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/ServerProcess.h"

using ServerFramework::CMassiveMsg;

enum
{
    CAS_MSG_RELAY = 0x6315,     // to the user's body (relayed, context = owner key)
    CAS_MSG_USER  = 0x3417,     // to the user's session
};

CCASChatManager g_CASChatManager;

// ---------------------------------------------------------------------------------------------
// CASChatSession

DWORD CASChatSession::GetChatID()
{
    return dwChatID;
}

DWORD CASChatSession::GetOwnerKey()
{
    return dwOwnerKey;
}

CASChatSession::CASChatSession(ServerFramework::CServerProcessBase* pProcess_, DWORD dwChatID_,
                               DWORD dwOwnerKey_, WORD wTargetBody_, DWORD dwSessionID_,
                               const std::string& strText_)
{
    pProcess = pProcess_;
    dwChatID = dwChatID_;
    wTargetBody = wTargetBody_;
    dwOwnerKey = dwOwnerKey_;
    dwSessionID = dwSessionID_;
    dwState = 2;
    strText = strText_;
}

bool CASChatSession::SendOpen()
{
    if (!pProcess)
        BSAssertFail();
    CMassiveMsg* pMsg = CMassiveMsg::Alloc(ServerFramework::MASSIVE_MODE_WRITE);
    pMsg->SetOpcode(CAS_MSG_RELAY);
    BYTE bType = 1;
    pMsg->Write(&dwOwnerKey, 4);
    pMsg->Write(&bType, 1);
    pMsg->Write(&dwChatID, 4);
    CASChat_WriteString(pMsg, strText);
    if (!ServerFramework::RelayMassiveMsgToBody_6008(pMsg, pProcess, wTargetBody, 0, 0,
                                                    dwOwnerKey))
    {
        LogPrintf(0x1000000, "CAS- Failed to relay chat message from GM");
        return false;
    }
    dwState = 0;
    return true;
}

// BUG(GM-029): the user notices are never released after SendMsg (as in the binary).
void CASChatSession::SendOpenToUser()
{
    if (!pProcess)
        BSAssertFail();
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(CAS_MSG_USER);
    BYTE bType = 0;
    pMsg->WriteBytes(&bType, 1);
    pMsg->WriteBytes(&dwChatID, 4);
    g_pBSNet->SendMsg(dwSessionID, pMsg);
    dwState = 1;
}

void CASChatSession::SendCloseToUser()
{
    if (!pProcess)
        BSAssertFail();
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(CAS_MSG_USER);
    BYTE bType = 1;
    pMsg->WriteBytes(&bType, 1);
    pMsg->WriteBytes(&dwChatID, 4);
    g_pBSNet->SendMsg(dwSessionID, pMsg);
    dwState = 2;
}

bool CASChatSession::SendClose()
{
    if (!pProcess)
        BSAssertFail();
    CMassiveMsg* pMsg = CMassiveMsg::Alloc(ServerFramework::MASSIVE_MODE_WRITE);
    pMsg->SetOpcode(CAS_MSG_RELAY);
    BYTE bType = 3;
    pMsg->Write(&dwOwnerKey, 4);
    pMsg->Write(&bType, 1);
    pMsg->Write(&dwChatID, 4);
    if (!ServerFramework::RelayMassiveMsgToBody_6008(pMsg, pProcess, wTargetBody, 0, 0,
                                                    dwOwnerKey))
    {
        LogPrintf(0x1000000, "CAS- Failed to relay close message from GM");
        return false;
    }
    dwState = 2;
    return true;
}

void CASChatSession::SendClosedToUser()
{
    if (!pProcess)
        BSAssertFail();
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(CAS_MSG_USER);
    BYTE bType = 2;
    pMsg->WriteBytes(&bType, 1);
    pMsg->WriteBytes(&dwChatID, 4);
    g_pBSNet->SendMsg(dwSessionID, pMsg);
    dwState = 2;
}

bool CASChatSession::SendTextFromGM(const std::string& strMsg)
{
    if (!pProcess)
        BSAssertFail();
    CMassiveMsg* pMsg = CMassiveMsg::Alloc(ServerFramework::MASSIVE_MODE_WRITE);
    pMsg->SetOpcode(CAS_MSG_RELAY);
    BYTE bType = 2;
    const char* psz = strMsg.c_str();
    pMsg->Write(&dwOwnerKey, 4);
    pMsg->Write(&bType, 1);
    pMsg->Write(&dwChatID, 4);
    WORD wLen = (WORD)lstrlenA(psz);
    pMsg->Write(&wLen, 2);
    if (wLen >= 1)
        pMsg->Write(psz, wLen);
    if (!ServerFramework::RelayMassiveMsgToBody_6008(pMsg, pProcess, wTargetBody, 0, 0,
                                                    dwOwnerKey))
    {
        LogPrintf(0x1000000, "CAS- Failed to relay chat message from GM");
        return false;
    }
    return true;
}

void CASChatSession::SendTextToUser(const std::string& strMsg)
{
    if (!pProcess)
        BSAssertFail();
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(CAS_MSG_USER);
    BYTE bType = 3;
    pMsg->WriteBytes(&bType, 1);
    pMsg->WriteBytes(&dwChatID, 4);
    *pMsg << strMsg.c_str();
    g_pBSNet->SendMsg(dwSessionID, pMsg);
}

CMassiveMsg* CASChat_WriteString(CMassiveMsg* pMsg, const std::string& str)
{
    WORD wLen = (WORD)str.size();
    pMsg->Write(&wLen, 2);
    if (wLen >= 1)
        pMsg->Write(str.c_str(), wLen);
    return pMsg;
}

// ---------------------------------------------------------------------------------------------
// CCASChatManager

CCASChatManager::CCASChatManager()
    : m_IDPool(1000, 0)
{
    m_pProcess = NULL;
}

CCASChatManager::~CCASChatManager()
{
    for (std::map<DWORD, CASChatSession*>::iterator it = m_mapSession.begin();
         it != m_mapSession.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapSession.clear();
}

void CCASChatManager::SetProcess(ServerFramework::CServerProcessBase* pProcess)
{
    m_pProcess = pProcess;
}

CASChatSession* CCASChatManager::Find(DWORD dwChatID)
{
    std::map<DWORD, CASChatSession*>::iterator it = m_mapSession.find(dwChatID);
    if (it == m_mapSession.end())
    {
        LogPrintf(0x1000000, "CAS- Chat session[%u] is not exist", dwChatID);
        return NULL;
    }
    return it->second;
}

CASChatSession* CCASChatManager::Create(DWORD dwOwnerKey, WORD wTargetBody, DWORD dwSessionID,
                                        const std::string& strText)
{
    DWORD dwChatID = m_IDPool.Pop();
    CASChatSession* pSession = new CASChatSession(m_pProcess, dwChatID, dwOwnerKey, wTargetBody,
                                                  dwSessionID, strText);
    m_mapSession.insert(std::make_pair(dwChatID, pSession));
    m_mapOwner.insert(std::make_pair(dwOwnerKey, dwChatID));
    return pSession;
}

void CCASChatManager::Remove(DWORD dwChatID)
{
    std::map<DWORD, CASChatSession*>::iterator it = m_mapSession.find(dwChatID);
    if (it == m_mapSession.end())
    {
        LogPrintf(0x1000000, "CAS- Chat session[%u] is not exist", dwChatID);
        return;
    }
    CASChatSession* pSession = it->second;
    DWORD dwOwnerKey = pSession->dwOwnerKey;
    delete pSession;
    std::map<DWORD, DWORD>::iterator itOwner = m_mapOwner.find(dwOwnerKey);
    if (itOwner != m_mapOwner.end())
        m_mapOwner.erase(itOwner);
    m_mapSession.erase(it);
    m_IDPool.Push(dwChatID);
}

bool CCASChatManager::HasOwner(DWORD dwOwnerKey)
{
    return m_mapOwner.find(dwOwnerKey) != m_mapOwner.end();
}

DWORD CCASChatManager::FindChatID(DWORD dwOwnerKey)
{
    std::map<DWORD, DWORD>::iterator it = m_mapOwner.find(dwOwnerKey);
    if (it == m_mapOwner.end())
        return (DWORD)-1;
    return it->second;
}

// BUG(GM-028): the collected chat IDs are not used: the loop closes the chats whose IDs are the
// indices 0..n-1 (as in the binary).
void CCASChatManager::CloseAllOfSession(DWORD dwSessionID)
{
    std::vector<DWORD> vecChatID;
    for (std::map<DWORD, CASChatSession*>::iterator it = m_mapSession.begin();
         it != m_mapSession.end(); ++it)
    {
        if (it->second->dwSessionID == dwSessionID)
            vecChatID.push_back(it->first);
    }
    for (DWORD i = 0; i < vecChatID.size(); ++i)
        CloseFromGM(i);
}

void CCASChatManager::CloseByOwnerKey(DWORD dwOwnerKey)
{
    std::map<DWORD, DWORD>::iterator it = m_mapOwner.find(dwOwnerKey);
    if (it != m_mapOwner.end())
        CloseFromUser(it->second);
}

bool CCASChatManager::Open(DWORD dwOwnerKey, WORD wTargetBody, DWORD dwSessionID,
                           const std::string& strText, DWORD* pdwChatID)
{
    if (HasOwner(dwOwnerKey))
        return false;
    CASChatSession* pSession = Create(dwOwnerKey, wTargetBody, dwSessionID, strText);
    if (!pSession)
        BSAssertFail();
    *pdwChatID = pSession->dwChatID;
    return pSession->SendOpen();
}

bool CCASChatManager::OpenToUser(DWORD dwChatID)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    pSession->SendOpenToUser();
    return true;
}

bool CCASChatManager::CloseToUser(DWORD dwChatID)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    pSession->SendCloseToUser();
    Remove(dwChatID);
    return true;
}

bool CCASChatManager::CloseFromGM(DWORD dwChatID)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    pSession->SendClose();
    Remove(dwChatID);
    return true;
}

bool CCASChatManager::CloseFromUser(DWORD dwChatID)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    pSession->SendClosedToUser();
    Remove(dwChatID);
    return true;
}

// The session's result is returned (the user-side sender below returns true).
bool CCASChatManager::SendTextFromGM(DWORD dwChatID, const std::string& strText)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    return pSession->SendTextFromGM(strText);
}

bool CCASChatManager::SendTextToUser(DWORD dwChatID, const std::string& strText)
{
    CASChatSession* pSession = Find(dwChatID);
    if (!pSession)
        return false;
    pSession->SendTextToUser(strText);
    return true;
}
