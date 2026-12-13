#include "SR_GameServer/ServiceCondition.h"

#include <math.h>
#include <stdlib.h>
#include <map>
#include <new>
#include <string>
#include <string.h>
#include <strsafe.h>
#include <stdio.h>                               // sprintf_s

#include "SR_GameServer/SiegeFortressCommon.h"
#include "SR_GameServer/Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/ShopAppFactory.h"       // SCNothing, SCUserLevelLimit, SCGuildLevelLimit
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/ZoeZoeRnd.h"             // CGCharSkillBlock::UseSkill (sub_61F580)

// ServiceCondition.cpp: the service condition manager (CServiceConditionMgr, ServiceCondition.h).
// The .obj 0x61BB60 .. 0x61C9D0 between ShopAppFactory.cpp and SiegeFortressCommon.cpp (files.tsv,
// cleanup pass); the file name follows the header (no __FILE__ anchor).

// sub_61BB60 (chunk 94)
CServiceConditionMgr::CServiceConditionMgr()
{
    if (g_pServiceConditionMgr)
        BSAssertFail();
    g_pServiceConditionMgr = this;
    Register(0);
    Register(SC_CODE_USER_LEVEL);
    Register(SC_CODE_GUILD_LEVEL);
}

// sub_61BC30
CServiceConditionMgr::~CServiceConditionMgr()
{
    // Register allocates three trivially destructible condition types. The base
    // has no virtual destructor. 61BC9E releases each allocation directly.
    for (ConditionMap::iterator it = m_mapCondition.begin(); it != m_mapCondition.end(); ++it)
        ::operator delete(it->second);
    m_mapCondition.clear();
    g_pServiceConditionMgr = NULL;
}

// 0xD15618
CServiceConditionMgr g_ServiceConditionMgr;

// sub_61BD40 (chunk 94)
SCGShopFiber* CServiceConditionMgr::Register(DWORD dwCode)
{
    SCGShopFiber* pCond;
    if (dwCode == 0)
        pCond = new SCNothing;
    else if (dwCode == SC_CODE_GUILD_LEVEL)
        pCond = new SCGuildLevelLimit;
    else if (dwCode == SC_CODE_USER_LEVEL)
        pCond = new SCUserLevelLimit;
    else
    {
        BSAssertFail();
        return NULL;
    }
    ConditionMap& map = g_ServiceConditionMgr.m_mapCondition;
    if (map.find(dwCode) != map.end())
        BSAssertFail();
    map.insert(ConditionMap::value_type(dwCode, pCond));
    return pCond;
}

// sub_61BE20
WORD CServiceConditionMgr::Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC)
{
    ConditionMap::iterator it = m_mapCondition.find(pCond->dwCode);
    if (it == m_mapCondition.end() || !it->second->IsValid(pCond))
    {
        BSAssertFail();
        return 2;
    }
    return it->second->Check(pCond, ppPC);
}
