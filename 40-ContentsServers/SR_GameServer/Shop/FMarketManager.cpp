#include "FleaMarket.h"
#include "FMarketManager.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <new>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_LogWriter.h"
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Storage.h"
#include "SR_GameServer/Item/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/Char/PCClientConfig.h"
#include "SR_GameServer/Item/GItem.h"
#include "SR_GameServer/Object/GObjExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/Object/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/TradeMgr.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Object/GObjChar.h"

// ---------------------------------------------------------------------------------------------
// CFMarketManager

// The pool is named "FleaMarket" (0x474650, its SetName clone 0x475130).
CFMarketManager::CFMarketManager()
    : m_Pool(NULL, 0, 500, "FleaMarket")
{
    static const char* const s_apszSuffix[] =
    {
        " ^_^;", "'s Shop", " :-p", " -_-v", " ~m^o^m~", " -,.-a", " :-D", "...",
        " Best Price, Best Goods !!!", " @_@", " :->",
    };
    for (size_t i = 0; i < sizeof(s_apszSuffix) / sizeof(s_apszSuffix[0]); ++i)
        g_vecFMarketTitleSuffix.push_back(std::string(s_apszSuffix[i]));
}

WORD CFMarketManager::Open(CGObjPC* pOwner, CMsg* pMsg, CFleaMarket** ppMarket)
{
    if (!pOwner)
        BSAssertFail();
    if (m_mapMarket.find(((CGObjChar*)pOwner)->GetObjectID()) != m_mapMarket.end())
        return 0x3C14;
    if (*ppMarket)
        BSAssertFail();
    *ppMarket = m_Pool.Alloc();
    if (!*ppMarket)
        BSAssertFail();
    WORD wResult = (*ppMarket)->Open(pOwner, pMsg);
    if (wResult != 1)
    {
        (*ppMarket)->Clear();
        m_Pool.Free(*ppMarket);
        return wResult;
    }
    m_mapMarket.insert(MarketMap::value_type(((CGObjChar*)pOwner)->GetObjectID(),
                                             *ppMarket));
    return 1;
}

void CFMarketManager::Close(DWORD dwOwnerID, WORD wReason)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it == m_mapMarket.end())
        return;
    CFleaMarket* pMarket = it->second;
    pMarket->Close(wReason);
    pMarket->Clear();
    // CChunkAllocatorST::Free without its NULL check.
    m_Pool.m_FreeQue.Push(pMarket);
    --m_Pool.m_nInUse;
    m_mapMarket.erase(it);
}

void CFMarketManager::OnSold(DWORD dwOwnerID)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it != m_mapMarket.end())
        it->second->OnSold();
}

void CFMarketManager::OnBought(DWORD dwOwnerID)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it != m_mapMarket.end())
        it->second->OnBought();
}
