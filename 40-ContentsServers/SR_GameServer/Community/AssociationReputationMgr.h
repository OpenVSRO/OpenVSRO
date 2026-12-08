#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

#include "SR_GameServer/GameExtern.h"          // g_pGuildWarManager
#include "SR_GameServer/GameSingleton.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"     // ASSOCIATION_REPUTATION, GuildWarTempleUserList
#include "BSLib/SingletonT.h"

class CGObjPC;

// AssociationReputationMgr.h: the game server's association reputation manager (RTTI
// CAssociationReputationMgr / CSingletonT<CAssociationReputationMgr>, vftable 0xAFE498 with the
// deleting destructor only, 0x50 bytes). A static object (0xCE2E78; sub_5B94A0 builds it inline
// and sets g_pGuildWarManager 0xD6A988). The rewrite keeps the name CAssociationReputationMgr:
// SR_ShardManager's CAssociationReputationMgr (AssociationReputation.h) is another layout.
// The reputation values of the two associations come from the shard manager (0x3542 notices;
// CGame::OnSetAssociationReputation), the temple user lists count the players of the temples.
class CAssociationReputationMgr : public CSingletonT<CAssociationReputationMgr>
{
public:
    // inlined in sub_5B94A0 (chunk 107): the singleton step, both reputations zeroed, the lists
    // built (sub_5B95D0), the atexit entry (sub_5B9740).
    CAssociationReputationMgr();
    // sub_5B96E0 (deleting destructor vf00 0x5B95B0): the lists (sub_5B9640), then the
    // singleton pointer.
    virtual ~CAssociationReputationMgr();                                            // 0

    // sub_5B9750 (block in eax, index in dl, manager in ecx): the reputation of the association
    // byIndex (0, 1) into pOut; FALSE for another index.
    BOOL GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex);
    // sub_5B97B0 (block in eax, index in dl, manager in ecx): the reverse copy; the index is
    // compared as a BYTE.
    BOOL SetReputation(ASSOCIATION_REPUTATION* pBlock, int nIndex);
    // sub_5B9810 (no object): the empty request 0x7CDC to the shard manager. eax: the result of
    // CMainProcess::SendToShardManager.
    static int RequestState();
    // sub_5B9840 (__thiscall; CGame::OnTimer_GuildWar; the object is not used): RequestState.
    int BroadcastState();
    // sub_5B9910 (player in ebx, manager pushed; CDataDrivenGameWorld::OnPCLeave): a player
    // leaves the temple user list of his job (by the game ID); TRUE when he was in it. FALSE for
    // a non-player or job 0; &pPC->m_Trijob NULL is asserted (FALSE).
    BOOL RemoveTempleUser(CGObjPC* pPC);
    // sub_5B9880 (manager in eax, player pushed; CDataDrivenGameWorld::vf14): the player joins
    // the end of the temple user list of his job; FALSE for a non-player or job 0.
    BOOL AddTempleUser(CGObjPC* pPC);

public:
    ASSOCIATION_REPUTATION  m_aReputation[2];   // +04 / +18
    GuildWarTempleUserList  m_listMerchant;     // +2C job 1 (trader)
    GuildWarTempleUserList  m_listHunter;       // +38 job 3
    GuildWarTempleUserList  m_listThief;        // +44 job 2
};

C_ASSERT(FIELD_OFFSET(CAssociationReputationMgr, m_aReputation) == 0x04);
C_ASSERT(FIELD_OFFSET(CAssociationReputationMgr, m_listMerchant) == 0x2C);
C_ASSERT(FIELD_OFFSET(CAssociationReputationMgr, m_listThief) == 0x44);
C_ASSERT(sizeof(CAssociationReputationMgr) == 0x50);

// 0xCE2E78: the static object (dynamic initializer sub_5B94A0).
extern CAssociationReputationMgr g_GuildWarManager;
