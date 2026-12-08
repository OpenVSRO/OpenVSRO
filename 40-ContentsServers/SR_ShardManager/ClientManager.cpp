#include "ClientManager.h"

#include <string.h>

#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerDataExtern.h"
#include "MainProcess.h"
#include "ShardExtern.h"
#include "GMLevelManager.h"

namespace
{

// The 6-byte block of the login info at +0x170 (read as one block).
struct LOGIN_MAC_BLOCK
{
    BYTE    ab[6];
};

} // namespace


C_ASSERT(FIELD_OFFSET(CClientManager, m_UserPool) == 0x60);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByJID) == 0xBC);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByName) == 0xE4);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByCharID) == 0x10C);
C_ASSERT(FIELD_OFFSET(CClientManager, m_setUser) == 0x134);
C_ASSERT(sizeof(CClientManager) == 0x140);

CClientManager::CClientManager()
{
}

// 0x6204 {DWORD JID, DWORD client session, BYTE, BYTE GM level, string account, DWORD, BYTE,
// 6 bytes, WORD play time}: a new user of the agent. 0x411 for a JID that is logged in, 0x40F
// when the session is not a known server body, 0x414 when the shard is full (GM levels allowed
// by the IP list excepted), 0x412 when the characters do not load.
WORD CClientManager::OnPrepareUser(CMsg* pMsg, DWORD* pdwJID)
{
    *pdwJID = pMsg->ReadForwardOnly<DWORD>();
    stdext::hash_map<DWORD, CUser*>::iterator itUser = m_hmapUserByJID.find(*pdwJID);
    if (itUser != m_hmapUserByJID.end())
    {
        CUser* pUser = itUser->second;
        DWORD dwState = pUser->m_dwState;
        LogPrintf(0x1000000, "DUPLICATED user is trying to LOGIN[jid: %d, name: %s, state: %d-%d]",
                  *pdwJID, pUser->m_LoginInfo.strCharName.c_str(), dwState, HIWORD(dwState));
        return SHARD_ERR_PREPARE_DUPLICATED;
    }

    sUserLoginInfo Info;
    Info.dwJID = *pdwJID;
    Info.dwAgentSessionID = pMsg->m_dwSessionID;
    Info.wAgentBodyID = CMainProcess::GetServerBodyIDIfGameServer(pMsg->m_dwSessionID);
    if (!Info.wAgentBodyID)
        return SHARD_ERR_PREPARE_BODY;
    pMsg->Read(Info.dwClientSessionID);
    pMsg->Read(Info.b014);
    pMsg->Read(Info.b015);
    Msg_ReadString(pMsg, Info.strAccountID);
    pMsg->Read(Info.dw018);
    pMsg->Read(Info.b016);
    LOGIN_MAC_BLOCK Mac;
    pMsg->Read(Mac);
    memcpy(&Info.dw170, &Mac, sizeof(Mac));
    pMsg->Read(Info.wPlayTime);

    if (m_hmapUserByJID.size() >= g_pSelfBody->pShard->w548 &&
        !GetSingleton_CGMLevelManager()->HasGMLevelForIP(Info.b015))
        return SHARD_ERR_PREPARE_MAX_USER;

    CDBRecordList lstCharID;
    if (CUser_DBBindRecord(&lstCharID, *pdwJID) <= 0)
        DB_AddNewUser(*pdwJID, Info.strAccountID.c_str(), &lstCharID);
    CUser* pUser = m_UserPool.Alloc();
    if (!pUser->LoadCharacters(lstCharID, Info))
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0);
        for (CDBRecordList::iterator it = lstCharID.begin(); it != lstCharID.end(); ++it)
            pTable->FreeRecord(*it);
        lstCharID.clear();
        if (pUser)
        {
            pUser->Reset();
            m_UserPool.Free(pUser);
        }
        return SHARD_ERR_PREPARE_CREATE;
    }
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0);
    for (CDBRecordList::iterator it = lstCharID.begin(); it != lstCharID.end(); ++it)
        pTable->FreeRecord(*it);
    lstCharID.clear();
    m_hmapUserByJID.insert(std::make_pair(*pdwJID, pUser));
    m_setUser.insert(pUser);
    return SHARD_RESULT_OK;
}
