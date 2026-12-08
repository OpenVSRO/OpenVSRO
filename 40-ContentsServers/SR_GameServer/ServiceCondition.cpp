#include "ServiceCondition.h"

#include <math.h>
#include <stdlib.h>
#include <map>
#include <string>
#include <string.h>
#include <strsafe.h>
#include <stdio.h>                               // sprintf_s

#include "SR_GameServer/SiegeFortress/SiegeFortressCommon.h"
#include "Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/Object/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "ServerCommon/RefData/RefDataShop.h"
#include "SR_GameServer/Shop/ShopAppFactory.h"       // SCNothing, SCUserLevelLimit, SCGuildLevelLimit
#include "SR_GameServer/GameWorld/MapFind.h"
#include "ZoeZoeRnd.h"             // CGCharSkillBlock::UseSkill (sub_61F580)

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
