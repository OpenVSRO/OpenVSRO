#include "SR_GameServer/ServiceCondition.h"
#include "ShopAppFactory.h"

#include "BSLib/BSDebug.h"

#include "SR_GameServer/Object/GObjNPCNPC.h"           // CGObjNPCNPC (GetRefObjID)
#include "SR_GameServer/Item/GPackageItem.h"         // CGShopAppGroup
#include "SR_GameServer/Object/GObjPC.h"               // CGObjPC::GetLevel, m_pGuildMember
#include "SR_GameServer/Guild/Guild.h"                // CGuild::GetLevelChecked

// 0xD6A9E4 (GameExtern.h): the CGShopFactory object (former placeholder g_pSilkmall).

// 0xD15604: sub_619B10 is its dynamic initializer.
CGShopFactory g_ShopFactory;

// sub_619B10: the base (sub_6169A0), then the CSingletonT step (asserted when the singleton is
// set already, then 0xD6A9E4 = this) and the vftable.
CGShopFactory::CGShopFactory()
{
}

// sub_619BB0 (chunk 94)
CGShopFactory::~CGShopFactory()
{
}

// sub_619C10 (chunk 94): the map is walked with checked iterators (STL_tree_Xinvarg_6 /
// Xiter_9 on a broken tree). The groups of the game server are CGShopAppGroup objects.
CShopAppGroup* CShopAppFactory::FindGroupByNPC(DWORD dwRefObjID)
{
    if (!dwRefObjID)
        return NULL;
    for (ShopAppGroupMap::iterator it = m_mapGroup.begin(); it != m_mapGroup.end(); ++it)
    {
        CShopAppGroup* pGroup = it->second;
        if (static_cast<CGShopAppGroup*>(pGroup)->GetNPCRefObjID() == dwRefObjID)
            return pGroup;
    }
    return NULL;
}

// sub_619AF0 (group in eax). Former placeholder SilkmallShop_GetNPCRefObjID.
DWORD CGShopAppGroup::GetNPCRefObjID() const
{
    if (!m_pNPC)
        return 0;
    return m_pNPC->GetRefObjID();
}

// 0xD6A9E8
CServiceConditionMgr* g_pServiceConditionMgr = NULL;

// SCNothing::vf01
WORD SCNothing::Check(const SC_CONDITION_HEAD* /*pCond*/, CGObjPC** /*ppPC*/)
{
    return 2;
}

// SCUserLevelLimit::vf00 (chunk 94)
BOOL SCUserLevelLimit::IsValid(const SC_CONDITION_HEAD* pCond)
{
    BOOL bValid = pCond->aParam[0].Param <= pCond->aParam[1].Param;
    if (!bValid)
        BSAssertFail();
    return bValid;
}

// SCUserLevelLimit::vf01 (chunk 94)
WORD SCUserLevelLimit::Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC)
{
    if (!ppPC)
        BSAssertFail();
    if (!*ppPC)
        BSAssertFail();
    if (!pCond)
        BSAssertFail();
    int nLevel = (*ppPC)->GetLevel();
    if (nLevel < pCond->aParam[0].Param || nLevel > pCond->aParam[1].Param)
        return 2;
    return 1;
}

// SCGuildLevelLimit::vf00 (chunk 94)
BOOL SCGuildLevelLimit::IsValid(const SC_CONDITION_HEAD* pCond)
{
    int nMax = pCond->aParam[1].Param;
    if (pCond->aParam[0].Param <= nMax && nMax <= 5)
        return TRUE;
    BSAssertFail();
    return FALSE;
}

// SCGuildLevelLimit::vf01 (chunk 94)
WORD SCGuildLevelLimit::Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC)
{
    if (!ppPC)
        BSAssertFail();
    if (!*ppPC)
        BSAssertFail();
    if (!pCond)
        BSAssertFail();
    CGuild* pGuild = (*ppPC)->m_pGuildMember;
    if (!pGuild)
        return 2;
    int nLevel = CGuild::GetLevelChecked(pGuild);
    if (nLevel < pCond->aParam[0].Param || nLevel > pCond->aParam[1].Param)
        return 2;
    return 1;
}

// sub_61A8E0
WORD SC_CheckConditions(CGObjPC* pPC,
                        const std::vector<RefConditionToSellPackageItem*>* pvecCond)
{
    return SC_CheckAll(*pvecCond, &pPC);
}

// sub_61B9F0
BOOL SpecialItemSet_Contains(const stdext::hash_set<int>& setID, int nID)
{
    return setID.find(nID) != setID.end();
}
