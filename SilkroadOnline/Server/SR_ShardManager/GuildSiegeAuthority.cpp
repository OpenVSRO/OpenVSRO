#include "SR_ShardManager/GuildSiegeAuthority.h"

#include <strsafe.h>

#include "BSLib/DB/Database.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngine.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/StringUtil.h"
#include "SR_ShardManager/ShardDBQueries.h"
#include "SR_ShardManager/AQServerEvent.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/ShardLogJobs.h"

enum
{
    SHARD_TABLE_GUILD_MEMBER = 0x0C,

    GUILD_MSG_ACK_WORLD1 = 0xB8F7,
    GUILD_MSG_NOTIFY_WORLD1 = 0x38F5,
    GUILD_NOTIFY_SIEGE_AUTHORITY = 46,
    GUILD_NOTIFY_SIEGE_AUTHORITY_RESET = 47,

    GUILD_OK_WORLD1 = 1,
    GUILD_ERR_FAILED_WORLD1 = 2,
    GUILD_ERR_GUILD_NOT_FOUND_WORLD1 = 0x4C0D,

    GUILD_MEMBER_GROUP_SIEGE_AUTHORITY = 10,
};

BOOL CGuild::ResetSiegeAuthority()
{
    char szQuery[0xC00];
    if (!m_pRecord || !g_pShardDB ||
        StringCchPrintfA(szQuery, 0xC00, "{?=CALL _Guild_ResetSiegeAuthority (%d)}",
                         GetID()) != S_OK)
    {
        BSAssertFail();
        return FALSE;
    }
    int nReturn = -1;
    int nStatus = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 7, szQuery,
                                                       DBEXEC_RETURN_INT, &nReturn);
    if (!SQL_SUCCEEDED(nStatus) || nReturn == -1)
    {
        std::string strName(m_pRecord->Name);
        LogPrintf(0x2000000, "GUILD[%s] SIEGE AUTHORITY RESET FAILED!", strName.c_str());
        return FALSE;
    }

    // The procedure cleared the authorities in the table already: the records follow without
    // being marked for the next update.
    for (GuildMemberMap::iterator it = m_mapMember.begin();
         it != m_mapMember.end(); ++it)
    {
        GuildMember* pMember = it->second;
        if (pMember->GetSiegeAuthority() > 2)
        {
            pMember->SetSiegeAuthority(GUILD_SIEGE_AUTH_NONE);
            pMember->m_pRecord->m_qwDirty &= ~(unsigned __int64)0x400;
        }
    }
    return TRUE;
}

WORD CGuild::SetMemberSiegeAuthority(DWORD dwCharID, BYTE byAuthority)
{
    if (!m_pRecord)
        return GUILD_ERR_FAILED_WORLD1;

    GuildMember* pMember = FindMember(dwCharID);
    BYTE byCurrent = pMember ? pMember->GetSiegeAuthority() : 0xFF;
    if (byCurrent == 0xFF)
        return GUILD_ERR_SIEGE_AUTH_NOT_MEMBER;

    if (byAuthority == GUILD_SIEGE_AUTH_NONE)
    {
        if (byCurrent == GUILD_SIEGE_AUTH_COMMANDER)
            return GUILD_ERR_SIEGE_AUTH_COMMANDER;
        if (byCurrent == GUILD_SIEGE_AUTH_NONE)
            return GUILD_ERR_SIEGE_AUTH_HAS_NONE;
    }
    else
    {
        if (byCurrent != GUILD_SIEGE_AUTH_NONE)
            return GUILD_ERR_SIEGE_AUTH_HAS_ONE;
        if (byAuthority == GUILD_SIEGE_AUTH_COMMANDER)
            return GUILD_ERR_SIEGE_AUTH_COMMANDER;
        DWORD dwLimit = 1;
        if (byAuthority == GUILD_SIEGE_AUTH_DEPUTY)
            dwLimit = 4;
        else if (byAuthority == GUILD_SIEGE_AUTH_SOLDIER)
            dwLimit = 10;
        if (CountMembersWithSiegeAuthority(byAuthority) >= dwLimit)
            return GUILD_ERR_SIEGE_AUTH_FULL;
    }

    if (!g_pShardDB || !g_pShardDB->GetTable(SHARD_TABLE_GUILD_MEMBER))
        return GUILD_ERR_FAILED_WORLD1;

    pMember->SetSiegeAuthority(byAuthority);
    std::string strQuery;
    if (!pMember->m_pRecord->BuildUpdate(strQuery, GUILD_MEMBER_GROUP_SIEGE_AUTHORITY) ||
        (CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 7, strQuery.c_str(),
                                              0, NULL) & ~1))
    {
        pMember->SetSiegeAuthority(byCurrent);
        return GUILD_ERR_FAILED_WORLD1;
    }
    return GUILD_OK_WORLD1;
}

void CGuildManager::SendSiegeAuthorityResult(DWORD dwGuildID, DWORD dwCharID, BYTE byAuthority)
{
    CMsg* pMsg = g_pNetEngine->AllocMsg(FALSE);
    pMsg->SetOpcode(GUILD_MSG_NOTIFY_WORLD1);
    BYTE bySubType = GUILD_NOTIFY_SIEGE_AUTHORITY;
    pMsg->WriteBytes(&bySubType, 1);
    pMsg->WriteBytes(&dwGuildID, 4);
    pMsg->WriteBytes(&dwCharID, 4);
    pMsg->WriteBytes(&byAuthority, 1);
    if (!g_pMainProcess)
        BSAssertFail();
    CMainProcess::BroadcastToGameServers(pMsg, NULL);
}

void CGuildManager::SendSiegeAuthorityReset(DWORD dwGuildID)
{
    CMsg* pMsg = g_pNetEngine->AllocMsg(FALSE);
    pMsg->SetOpcode(GUILD_MSG_NOTIFY_WORLD1);
    BYTE bySubType = GUILD_NOTIFY_SIEGE_AUTHORITY_RESET;
    pMsg->WriteBytes(&bySubType, 1);
    pMsg->WriteBytes(&dwGuildID, 4);
    if (!g_pMainProcess)
        BSAssertFail();
    CMainProcess::BroadcastToGameServers(pMsg, NULL);
}

void CGuildManager::ResetSiegeAuthority(DWORD dwGuildID)
{
    CGuildManager* pMgr = GetSingleton_CGuildManager();
    if (!dwGuildID)
        return;
    CGuild* pGuild = pMgr->FindGuildT(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    if (pGuild->ResetSiegeAuthority())
        CGuildManager::SendSiegeAuthorityReset(dwGuildID);
}

void CGuildManager::OnSetSiegeAuthority(CMsg* pMsg)
{
    DWORD dwSessionID = pMsg->m_dwSessionID;
    DWORD dwRequestID;
    DWORD dwGuildID;
    DWORD dwCharID;
    BYTE byAuthority;
    *pMsg >> dwRequestID;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> byAuthority;

    WORD wResult;
    CGuild* pGuild = FindGuildT(dwGuildID);
    if (!pGuild)
    {
        wResult = GUILD_ERR_GUILD_NOT_FOUND_WORLD1;
    }
    else
    {
        wResult = pGuild->SetMemberSiegeAuthority(dwCharID, byAuthority);
        if (wResult == GUILD_OK_WORLD1)
        {
            CMsg* pAck = AllocAck(dwRequestID);
            BYTE byOk = 1;
            pAck->WriteBytes(&byOk, 1);
            g_pNetEngine->SendMsg(dwSessionID, pAck);
            g_pNetEngine->ReleaseMsg(pAck);
            SendSiegeAuthorityResult(dwGuildID, dwCharID, byAuthority);
            return;
        }
    }
    CMsg* pAck = AllocAck(dwRequestID);
    BYTE byFailed = 2;
    pAck->WriteBytes(&byFailed, 1);
    pAck->WriteBytes(&wResult, 2);
    g_pNetEngine->SendMsg(dwSessionID, pAck);
    g_pNetEngine->ReleaseMsg(pAck);
}
