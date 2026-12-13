#include "ServerCommon/ShopApp.h"

#include <string.h>
#include <strsafe.h>

#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"             // RefObjCommon::TypeID
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"

// ShopApp.cpp: CShopApp, CShopAppGroup and CShopDataModel (ShopApp.h). The file is linked into
// the game server only (the shard manager has no shops).

// The game server's reference data (0xD6AA14, SR_GameServer\GameServerExtern.h). Declared here
// because ServerCommon includes no game server header; the object is the shared reference data
// (CReferenceData layout, +0x194 the stock period rows).
class CReferenceData;
extern CReferenceData* g_pGameReferenceData;

// 0xD6AA20

// ---------------------------------------------------------------------------------------------
// CShopApp

// sub_866F80
CShopApp::CShopApp()
{
    m_pRefShop = NULL;
    m_pGroup = NULL;
    m_pGoods = NULL;
}

CShopApp::~CShopApp()
{
    ReleaseGoods();
}

// CShopApp::vf02
int CShopApp::Initialize(CShopAppGroup* pGroup, const RefShop* pRefShop)
{
    if (m_pGroup)
        BSAssertFail();
    if (m_pRefShop)
        BSAssertFail();
    m_pGroup = pGroup;
    m_pRefShop = pRefShop;
    return 1;
}

// CShopApp::vf03
int CShopApp::LoadGoods()
{
    if (!m_pRefShop)
        BSAssertFail();
    BuildGoods();
    return 1;
}

// CShopApp::vf04
int CShopApp::ReleaseGoods()
{
    if (m_pGoods && g_pShopDataModel)
        g_pShopDataModel->ReleaseGoods(this);
    m_pGoods = NULL;
    return 1;
}

// CShopApp::vf05 (0x867480). The shop itself is not used. Per currency of the reference's
// price mask (read again every round; the currency table fetched and unused, the index assert
// never fires): gold through the package item's slot 3, currency 4 costs 0, the others through
// CalcCurrencyPrice; a result 1 stores the cost into *pPrice (RefPrice::SetCost). The cost
// variable is shared by the rounds (only currency 4 clears it). ax: 1.
WORD CShopApp::CalcPrice(CPackageItem* pPackageItem, RefPrice* pPrice, WORD* pwCount,
                         void* pBuyer)
{
    __int64 nCost = 0;
    for (int i = 0; i < REF_PRICE_CURRENCY_COUNT; ++i)
    {
        DWORD dwMask = pPackageItem->m_pRef->Price.dwMask;
        RefPrice::GetCurrencyTypeTable();
        if (i >= REF_PRICE_CURRENCY_COUNT)
        {
            BSAssertFail();
            BSAssertFail();
        }
        if (!((1 << i) & dwMask))
            continue;
        if (i == 0)
        {
            if (pPackageItem->CalcPrice(&nCost, pwCount, pBuyer) != 1)
                continue;
        }
        else if (i == 4)
        {
            nCost = 0;
        }
        else if (pPackageItem->CalcCurrencyPrice(i, &nCost, *pwCount) != 1)
        {
            continue;
        }
        pPrice->SetCost(i, nCost);
    }
    return 1;
}

// sub_867420
int CShopApp::BuildGoods()
{
    if (!m_pRefShop)
        BSAssertFail();
    if (!g_pShopDataModel)
        BSAssertFail();
    m_pGoods = g_pShopDataModel->GetGoods(this);
    return 1;
}

// sub_867000
void CShopApp::LoadStockQuantity(CPackageItem* pPackageItem)
{
    if (!pPackageItem)
        BSAssertFail();
    CDBRecordList listRecord;
    if (!g_pShardDB)
        BSAssertFail();
    CDBTable* pTable = g_pShardDB->GetTable(0x23);
    char szWhere[0xC00];
    StringCchPrintfA(szWhere, 0xC00,
                     "WHERE RefShopGroupCodeName='%s' AND RefPackageItemCodeName='%s' AND "
                     "Service = 1",
                     GetGroup()->m_pRef->CodeName128.c_str(),
                     pPackageItem->m_pRef->CodeName128.c_str());
    pTable->SelectWhere(szWhere, 1, &listRecord, 0);
    if (listRecord.size() > 1)
        BSAssertFail();
    if (!listRecord.empty())
    {
        pPackageItem->m_pRecord18 = listRecord.front();
        GetGroup()->AddStockQuantityItem(pPackageItem);
    }
}

// sub_867190. The binary compares the code names with the characters of the shorter one and
// then the lengths (std::string ==).
void CShopApp::LoadStockPeriod(CPackageItem* pPackageItem)
{
    if (!pPackageItem)
    {
        BSAssertFail();
        return;
    }
    std::string strGroup(GetGroup()->m_pRef->CodeName128.c_str());
    std::string strPackageItem(pPackageItem->m_pRef->CodeName128.c_str());
    if (!g_pGameReferenceData)
        BSAssertFail();
    CReferenceData* pRefData = reinterpret_cast<CReferenceData*>(g_pGameReferenceData);
    for (CReferenceData::RefShopItemStockPeriodMap::iterator it =
             pRefData->m_mapShopItemStockPeriod.begin();
         it != pRefData->m_mapShopItemStockPeriod.end(); ++it)
    {
        const RefShopItemStockPeriod* pPeriod = it->second;
        if (pPeriod->str0C == strGroup && pPeriod->str28 == strPackageItem)
        {
            pPackageItem->m_pStockPeriod = pPeriod;
            GetGroup()->AddStockPeriodItem(pPackageItem);
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CShopAppGroup

// sub_867540
void CShopAppGroup::AddStockQuantityItem(CPackageItem* pPackageItem)
{
    if (!pPackageItem)
        BSAssertFail();
    if (!pPackageItem->m_pRef)
        BSAssertFail();
    DWORD dwID = pPackageItem->m_pRef->ID;
    if (m_mapStockQuantity.find(dwID) == m_mapStockQuantity.end())
    {
        if (!pPackageItem->m_pRef)
            BSAssertFail();
        m_mapStockQuantity.insert(std::make_pair(pPackageItem->m_pRef->ID, pPackageItem));
    }
}

// sub_8675D0
void CShopAppGroup::AddStockPeriodItem(CPackageItem* pPackageItem)
{
    if (!pPackageItem)
    {
        BSAssertFail();
        return;
    }
    if (!pPackageItem->m_pRef)
        BSAssertFail();
    DWORD dwID = pPackageItem->m_pRef->ID;
    if (m_mapStockPeriod.find(dwID) == m_mapStockPeriod.end())
    {
        if (!pPackageItem->m_pRef)
            BSAssertFail();
        m_mapStockPeriod.insert(std::make_pair(pPackageItem->m_pRef->ID, pPackageItem));
    }
}

// ---------------------------------------------------------------------------------------------
// CShopDataModel

// Inlined in sub_8668C0 (the dynamic initializer of the static object 0xD23708): asserts an
// existing model, then g_pShopDataModel (set before the vftable and the map, sub_867B80).
CShopDataModel::CShopDataModel()
{
}

// 0xD23708 (sub_8668C0 constructs it; the unwind 0x867B70 clears g_pShopDataModel).
CShopDataModel g_ShopDataModel;

// Remove only this owner's entries. Reference data may already be gone at shutdown.
static void RemoveStockBindings(std::map<DWORD, CPackageItem*>& stock, CShopApp* pShop)
{
    for (std::map<DWORD, CPackageItem*>::iterator it = stock.begin(); it != stock.end();)
    {
        if (it->second && it->second->m_pOwner == pShop)
            stock.erase(it++);
        else
            ++it;
    }
}

static void DeleteShopGoods(ShopGoods* pGoods)
{
    for (ShopGoods::iterator itTab = pGoods->begin(); itTab != pGoods->end(); ++itTab)
    {
        ShopTabGoods* pTab = *itTab;
        for (ShopTabGoods::iterator it = pTab->begin(); it != pTab->end(); ++it)
        {
            delete *it;
        }
        delete pTab;
    }
    delete pGoods;
}

// sub_8669B0. The model and the shop factory can be destroyed in either order.
CShopDataModel::~CShopDataModel()
{
    while (!m_mapGoods.empty())
        ReleaseGoods(m_mapGoods.begin()->first);
}

void CShopDataModel::ReleaseGoods(CShopApp* pShop)
{
    GoodsMap::iterator it = m_mapGoods.find(pShop);
    if (it == m_mapGoods.end())
        return;
    ShopGoods* pGoods = it->second;
    m_mapGoods.erase(it);
    pShop->m_pGoods = NULL;
    if (pShop->m_pGroup)
    {
        RemoveStockBindings(pShop->m_pGroup->m_mapStockQuantity, pShop);
        RemoveStockBindings(pShop->m_pGroup->m_mapStockPeriod, pShop);
    }
    DeleteShopGoods(pGoods);
}

// sub_866BE0. Packages refer to their owning shop, NPC and group-specific stock.
ShopGoods* CShopDataModel::GetGoods(CShopApp* pShop)
{
    if (!pShop)
        BSAssertFail();
    if (!pShop->m_pRefShop)
        BSAssertFail();
    GoodsMap::iterator itFound = m_mapGoods.find(pShop);
    if (itFound != m_mapGoods.end())
        return itFound->second;

    const RefShop* pRefShop = pShop->m_pRefShop;
    ShopGoods* pGoods = new ShopGoods;
    int nTabCount = (int)pRefShop->m_vecRefShopTabs.size();
    if (nTabCount <= 0)
        BSAssertFail();
    for (int nTab = 0; nTab < nTabCount; ++nTab)
    {
        const RefShopTab* pTab = pRefShop->m_vecRefShopTabs.at(nTab);
        int nSlotCount = (int)pTab->m_AssignedGoods.size();
        if (nSlotCount > MAX_ITEM_PER_SHOP_TAB)
            BSAssertFail();
        ShopTabGoods* pTabGoods = new ShopTabGoods;
        pTabGoods->resize(nSlotCount);
        for (ShopTabGoods::iterator it = pTabGoods->begin(); it != pTabGoods->end(); ++it)
            *it = NULL;
        for (int nSlot = 0; nSlot < nSlotCount; ++nSlot)
        {
            const RefShopGoods* pRefGoods = pTab->m_AssignedGoods.at(nSlot);
            if (!pRefGoods)
                continue;
            if (!pRefGoods->m_pRefPackageItem || pRefGoods->m_btSlotIndex >= pTabGoods->size() ||
                pTabGoods->at(pRefGoods->m_btSlotIndex))
            {
                BSAssertFail();
                continue;
            }
            CPackageItem* pPackageItem = pShop->CreatePackageItem();
            pPackageItem->Initialize(pShop, pRefGoods->m_pRefPackageItem);
            pShop->LoadStockQuantity(pPackageItem);
            pShop->LoadStockPeriod(pPackageItem);
            pTabGoods->at(pRefGoods->m_btSlotIndex) = pPackageItem;
        }
        pGoods->push_back(pTabGoods);
    }
    m_mapGoods.insert(std::make_pair(pShop, pGoods));
    return pGoods;
}

// ---------------------------------------------------------------------------------------------
// CShopAppGroup: the goods lookups (chunk 108)

namespace
{

const char s_szShopAppFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\ShopApp.cpp";

// The tab vector of the shop at the index; a NULL tab asserts in the dialog (line nLine) and
// is used anyway.
ShopTabGoods* GetCheckedTab(CShopApp* pShop, WORD wTab, int nLine)
{
    ShopGoods& goods = *pShop->m_pGoods;
    ShopTabGoods* pTab = NULL;
    if (!goods.empty() && wTab < (WORD)goods.size())
        pTab = goods.at(wTab);
    if (!pTab && !BSAssertDialog(nLine, s_szShopAppFile, "pvec_PackageItem"))
        DebugBreak();
    return pTab;
}

// One TypeID field of the key: 0 matches every value.
inline BOOL TypeIDFieldMatches(WORD wKeyField, WORD wField)
{
    return !wKeyField || wKeyField == wField;
}

}  // namespace

// sub_867660 (group in eax, RefItemID in ebx). The tabs are counted with GetTabCount (WORD).
BOOL CShopAppGroup::HasRefItem(DWORD dwRefItemID)
{
    for (std::vector<CShopApp*>::iterator it = m_vecShopApp.begin(); it != m_vecShopApp.end();
         ++it)
    {
        CShopApp* pShop = *it;
        for (WORD wTab = 0; wTab < pShop->GetTabCount(); ++wTab)
        {
            ShopTabGoods* pTab = GetCheckedTab(pShop, wTab, 343);
            for (ShopTabGoods::iterator itItem = pTab->begin(); itItem != pTab->end(); ++itItem)
            {
                CPackageItem* pPackageItem = *itItem;
                if (!pPackageItem)
                    continue;
                const std::vector<RefScrapOfPackageItem*>& vecScrap =
                    pPackageItem->m_pRef->m_vecAssignedScrapOfPackageItems;
                for (std::vector<RefScrapOfPackageItem*>::const_iterator itScrap =
                         vecScrap.begin();
                     itScrap != vecScrap.end(); ++itScrap)
                {
                    if ((*itScrap)->RefItemID == dwRefItemID)
                        return TRUE;
                }
            }
        }
    }
    return FALSE;
}

// sub_867850 (group in eax, key pushed): the WORD at the key is a TypeID mask (TID1 bits 2-4,
// TID2 5-6, TID3 7-10, TID4 11-15; a 0 field matches every value) compared with the TypeID of
// the reference object of each scrap item.
BOOL CShopAppGroup::HasGoodsOfKey(const DWORD* pdwKey)
{
    for (std::vector<CShopApp*>::iterator it = m_vecShopApp.begin(); it != m_vecShopApp.end();
         ++it)
    {
        CShopApp* pShop = *it;
        for (WORD wTab = 0; wTab < pShop->GetTabCount(); ++wTab)
        {
            ShopTabGoods* pTab = GetCheckedTab(pShop, wTab, 387);
            for (ShopTabGoods::iterator itItem = pTab->begin(); itItem != pTab->end(); ++itItem)
            {
                CPackageItem* pPackageItem = *itItem;
                if (!pPackageItem)
                    continue;
                const std::vector<RefScrapOfPackageItem*>& vecScrap =
                    pPackageItem->m_pRef->m_vecAssignedScrapOfPackageItems;
                DWORD dwCount = (DWORD)vecScrap.size();
                if (!dwCount)
                    continue;
                WORD wKey = *(const WORD*)pdwKey;
                for (DWORD i = 0; i < dwCount; ++i)
                {
                    WORD wTypeID = vecScrap.at(i)->m_pRefObjItem->TypeID;
                    if (TypeIDFieldMatches((WORD)(((BYTE)wKey >> 2) & 7),
                                           (WORD)(((BYTE)wTypeID >> 2) & 7))
                        && TypeIDFieldMatches((WORD)(((BYTE)wKey >> 5) & 3),
                                              (WORD)(((BYTE)wTypeID >> 5) & 3))
                        && TypeIDFieldMatches((WORD)((wKey >> 7) & 0x0F),
                                              (WORD)((wTypeID >> 7) & 0x0F))
                        && TypeIDFieldMatches((WORD)(wKey >> 11), (WORD)(wTypeID >> 11)))
                    {
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}
