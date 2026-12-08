#include "ServerCommon/Community/GuildCommon.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/Guild/Guild.h"

#include <winsock2.h>
#include <windows.h>
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include "SR_GameServer/GameWorld/GameWorldExtern.h"     // ASSOCIATION_REPUTATION
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/Object/GObjPC.h"              // m_Trijob
#include "AssociationReputationMgr.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"           // g_pShardDB

// Alliance.cpp: the game server's members of CAlliance (GuildCommon.h). The guild of a slot is
// looked up in the guild manager, which is asserted for every slot that holds a guild.

// GuildWarManager.cpp: the members of the association reputation manager (CAssociationReputationMgr,
// RTTI CAssociationReputationMgr; AssociationReputationMgr.h).

namespace
{

const int ALLIANCE_SLOT_COUNT = 8;

inline CGuild* FindAllyGuild(DWORD dwGuildID)
{
    return GetSingleton_CGuildManager()->FindGuild(dwGuildID);
}

}  // namespace

// sub_5B8C70
void CAlliance::SetGuild(DWORD dwGuildID, BYTE bySlot)
{
    if (m_pRecord->Ally[bySlot])
    {
        BSAssertFail();
        LogPrintf(0x1000000,
                  "Anohter Alliance guild is set in that index!! AllianceID[%d] GuildID[%d] Index[%d]",
                  m_pRecord->ID, dwGuildID, bySlot);
        return;
    }
    m_pRecord->SetAlly(bySlot, (int)dwGuildID);
}

// sub_5B9000
void CAlliance::NotifyGuildInfo(CGuild* pGuild, BYTE byMask)
{
    if (!pGuild)
        return;
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwOwnID != dwGuildID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyInfo(pGuild, byMask);
        }
    }
}

// sub_5B9350
int CAlliance::GetCurCrestRevChecked() const
{
    if (!m_pRecord)
        BSAssertFail();
    return m_pRecord->CurCrestRev;
}

// sub_5B9190
void CAlliance::BroadcastMsg(CMsg* pMsg)
{
    if (!pMsg)
        return;
    for (BYTE i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (!pGuild)
            continue;
        CMsg* pCopy = g_pBSNet->AllocMsg(FALSE);
        if (!pCopy)
            return;
        pCopy->SetOpcode(pMsg->GetOpcode());
        pCopy->CopyPayloadFrom(pMsg, 0);
        pGuild->BroadcastToLocalMember(pCopy, 0);
    }
    g_pBSNet->ReleaseMsg(pMsg);
}

// sub_5B90E0
BOOL CAlliance::BroadcastToMemberRegions(CMsg* pMsg)
{
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (!pGuild)
            continue;
        CMsg* pCopy = g_pBSNet->AllocMsg(FALSE);
        pCopy->SetOpcode(pMsg->GetOpcode());
        pCopy->CopyPayloadFrom(pMsg, 0);
        pGuild->BroadcastToMemberRegions(pCopy);
    }
    return g_pBSNet->ReleaseMsg(pMsg);
}

// sub_5B92F0
void CAlliance::SetCurCrestRev(int nCrestRev)
{
    if (!m_pRecord)
        BSAssertFail();
    m_pRecord->SetColumn(&InstanceAlliedClanData::CurCrestRev, nCrestRev);
    if (!nCrestRev)
        m_pRecord->SetColumn(&InstanceAlliedClanData::LastCrestRev, 0);
}

// sub_5B9370
void CAlliance::WriteGuildNames(CMsg* pMsg)
{
    BYTE byCount = CountGuilds();
    pMsg->WriteBytes(&byCount, 1);
    std::string strName;
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
        {
            pGuild->GetName(strName);
            *pMsg << strName.c_str();
        }
    }
}

// sub_5B9080
void CAlliance::SendChatToLocal(BYTE byType, const std::string& strName,
                                const std::string& strText)
{
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->SendChatToLocal(strText, strName, byType);
    }
}

// sub_5B8F80
void CAlliance::NotifyGuildJoined(CGuild* pGuild)
{
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwGuildID != dwOwnID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyJoined(pGuild);
        }
    }
}

// DB_Delete_allied (0x5B8CF0)
BOOL CAlliance::RemoveGuild(DWORD dwGuildID, BYTE byReason)
{
    for (BYTE i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwSlotGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwSlotGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwSlotGuildID);
        if (!pGuild)
        {
            BSAssertFail();
            LogPrintf(0x1000000,
                      "Delete allied guild error!! (guild is not alliance) Alliance[%d] Guild [%d]",
                      m_pRecord->ID, dwGuildID);
            return FALSE;
        }
        pGuild->OnAllianceGuildRemoved(dwGuildID, byReason);
        if (dwSlotGuildID == dwGuildID)
            m_pRecord->SetAlly(i, 0);
    }
    return TRUE;
}

// sub_5B8DD0
void CAlliance::Disband()
{
    if (!m_pRecord)
        return;
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        m_pRecord->SetAlly(i, 0);
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->OnAllianceDisbanded();
    }
    ReleaseRecord();
}

// sub_5B9280
void CAlliance::NotifyGuildRenamed(CGuild* pGuild)
{
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwGuildID != dwOwnID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyRenamed(pGuild);
        }
    }
}

// sub_5B8EB0. The guilds come from the guild manager's hash map (the folded find 0x411600).
void CAlliance::WriteToMsg(CMsg* pMsg)
{
    pMsg->WriteBytes(&m_pRecord->ID, 4);
    pMsg->WriteBytes(&m_pRecord->CurCrestRev, 4);
    DWORD dwMasterGuildID = GetMasterGuildID();
    pMsg->WriteBytes(&dwMasterGuildID, 4);
    BYTE byCount = CountGuilds();
    pMsg->WriteBytes(&byCount, 1);
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->WriteInfo(pMsg, 0xFF);
    }
}

// 0xD6A988

// Inlined in sub_5B94A0: the singleton step (an existing g_pGuildWarManager asserts), the nine
// bytes and the two DWORDs of both reputations zeroed, the three lists built (sub_5B95D0).
CAssociationReputationMgr::CAssociationReputationMgr()
{
    for (int i = 0; i < 2; ++i)
    {
        for (int n = 0; n < 9; ++n)
            m_aReputation[i].ab[n] = 0;
        m_aReputation[i].dw0C = 0;
        m_aReputation[i].dw10 = 0;
    }
}

// 0xCE2E78: sub_5B94A0 is its dynamic initializer, sub_5B9740 registers the destructor
// (sub_5B9850) with atexit.
CAssociationReputationMgr g_GuildWarManager;

// sub_5B9880 (manager in eax, player pushed; CDataDrivenGameWorld::vf14, the world entry of a
// temple): the player joins the end of the temple user list of his job. FALSE for a non-player
// or job 0; &pPC->m_Trijob NULL is asserted (FALSE). A job above 3 leaves the list NULL and
// crashes on it like RemoveTempleUser. TRUE.
BOOL CAssociationReputationMgr::AddTempleUser(CGObjPC* pPC)
{
    if (pPC->IsPC() != 1)
        return FALSE;
    PC_TRIJOB_BLOCK* pTrijob = &pPC->m_Trijob;
    if (!pTrijob)
    {
        BSAssertFail();
        return FALSE;
    }
    GuildWarTempleUserList* pList = NULL;
    switch (pTrijob->GetJobType())
    {
    case 0:
        return FALSE;
    case 1:
        pList = &m_listMerchant;
        break;
    case 2:
        pList = &m_listThief;
        break;
    case 3:
        pList = &m_listHunter;
        break;
    default:
        break;
    }
    pList->push_back(pPC);
    return TRUE;
}

// sub_5B96E0: the lists go (sub_5B9640), then the singleton base clears g_pGuildWarManager.
CAssociationReputationMgr::~CAssociationReputationMgr()
{
}

// sub_5B9750 (block in eax, index in dl, manager in ecx)
BOOL CAssociationReputationMgr::GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex)
{
    if (byIndex == 0)
    {
        *pOut = m_aReputation[0];
        return TRUE;
    }
    if (byIndex == 1)
    {
        *pOut = m_aReputation[1];
        return TRUE;
    }
    return FALSE;
}

// sub_5B97B0 (block in eax, index in dl, manager in ecx): the index is compared as a BYTE.
BOOL CAssociationReputationMgr::SetReputation(ASSOCIATION_REPUTATION* pBlock, int nIndex)
{
    if ((BYTE)nIndex == 0)
    {
        m_aReputation[0] = *pBlock;
        return TRUE;
    }
    if ((BYTE)nIndex == 1)
    {
        m_aReputation[1] = *pBlock;
        return TRUE;
    }
    return FALSE;
}

// sub_5B9810
int CAssociationReputationMgr::RequestState()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    *pMsg->m_pOpcode = 0x7CDC;
    return CMainProcess::SendToShardManager(pMsg);
}

// sub_5B9840: push ecx / call sub_5B9810 / pop ecx (IDA PRE92 "atexit stub thunk" was wrong).
int CAssociationReputationMgr::BroadcastState()
{
    return RequestState();
}

// sub_5B9910. A job above 3 leaves the list NULL and crashes on it (the job types are 0 .. 3).
BOOL CAssociationReputationMgr::RemoveTempleUser(CGObjPC* pPC)
{
    if (pPC->IsPC() != 1)
        return FALSE;
    PC_TRIJOB_BLOCK* pTrijob = &pPC->m_Trijob;
    if (!pTrijob)
    {
        BSAssertFail();
        return FALSE;
    }
    GuildWarTempleUserList* pList = NULL;
    switch (pTrijob->GetJobType())
    {
    case 0:
        return FALSE;
    case 1:
        pList = &m_listMerchant;
        break;
    case 2:
        pList = &m_listThief;
        break;
    case 3:
        pList = &m_listHunter;
        break;
    default:
        break;
    }
    for (GuildWarTempleUserList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        if ((*it)->m_dwGameID == pPC->m_dwGameID)
        {
            pList->erase(it);
            return TRUE;
        }
    }
    return FALSE;
}

namespace
{

const unsigned int GUILD_TABLE_ALLIEDCLANS  = 0x0D;

// The inlined table lookup: g_pShardDB is asserted (and used anyway), a short vector asserts and
// gives NULL (CShardDB::GetTable).
CDBTable* GuildTable(unsigned int nIndex)
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(nIndex);
}

}  // namespace

// CAlliance::ReleaseRecord (0x5B8BF0; alliance in esi): returns the record to the allied clans
// table. Without the shard DB the assert is followed by the NULL read; a short table vector
// asserts and frees through a NULL table.
void CAlliance::ReleaseRecord()
{
    if (!m_pRecord)
        return;
    GuildTable(GUILD_TABLE_ALLIEDCLANS)->FreeRecord(m_pRecord);
    m_pRecord = NULL;
}
