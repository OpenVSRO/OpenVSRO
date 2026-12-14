#include "CSOPackageItem.h"

#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CSOItem.h"
#include "TypeID.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"

// 0x8BF150. m_pPackage is left as it is until SelectPackage.
CSOPackageItem::CSOPackageItem()
{
    AddObjectFlags(OBJECT_FLAG_PACKAGE);
}

// 0x8BF1E0
CSOPackageItem::~CSOPackageItem()
{
    for (ItemVec::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it)
    {
        CSOItem* pItem = *it;
        if (pItem)
        {
            // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
            pItem->~CSOItem();
            MemCacheFree(pItem);
        }
    }
    m_vecItems.clear();
}

// 0x8BF380 (slot 2): scalar deleting destructor emitted from the virtual ~CSOPackageItem:
// ~CSOPackageItem, then MemCacheFree (0xB96130) of this when flags bit 0 is set.

// 0x8BF0A0
void CSOPackageItem::SelectPackage(DWORD dwPackageId)
{
    m_pPackage = g_GlobalDataManager.FindPackageItem(dwPackageId);
}

// 0x8BF0D0
bool CSOPackageItem::HasSeveralItems()
{
    return !m_vecItems.empty() && m_vecItems.size() >= 2;
}

// 0x8BF310. The original also passes each item to an empty function (nullsub 0x8BA710).
void CSOPackageItem::RefreshItems()
{
    for (ItemVec::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it)
    {
        CSOItem* pItem = *it;
        pItem->SetRefItemId(pItem->GetRefItemId());
    }
}

// 0x8BF3A0. A package that was not found builds nothing, and a scrap row whose item cannot be
// allocated or is unknown is skipped (the original dereferences the NULLs).
void CSOPackageItem::BuildItems()
{
    if (!m_pPackage)
        return;
    LVector<CRefScrapOfPackageItemData*>::Type* pScraps = m_pPackage->GetItems();
    for (LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it)
    {
        SRefScrapOfPackageItemData* pScrap = &(*it)->m_Data;
        SItemRecord* pScrapItem = g_GlobalDataManager.GetItemData((DWORD)pScrap->nScrapItemID);
        if (!pScrapItem)
            continue;
        void* pMemory = MemCacheAlloc(sizeof(CSOItem));
        if (!pMemory)
            continue;
        CSOItem* pItem = new (pMemory) CSOItem;

        pItem->SetRefItemId((DWORD)pScrap->nScrapItemID);
        pItem->SetOptLevel(pScrap->byField);
        pItem->ApplyAllStatRolls(pScrapItem->wTypeBits);

        // An expendable comes as a full stack; anything else as one piece with the row's durability.
        if (g_GlobalDataManager.GetTIDFromObjectID((DWORD)pScrap->nScrapItemID).IsExpendable())
        {
            pItem->SetQuantity(pItem->GetRefObjData()->dwExt1C0);
            pItem->SetDurability(0);
        }
        else
        {
            pItem->SetQuantity(1);
            pItem->SetDurability((DWORD)pScrap->nB);
        }

        // The magic parameters: byC (id low dword, value high dword) pairs of allV.
        pItem->SetMagicParamNum(pScrap->byC);
        for (int i = 0; i < pScrap->byC; ++i)
        {
            unsigned __int64 qwParam = (unsigned __int64)pScrap->allV[i];
            pItem->AddMagicParam((WORD)(DWORD)qwParam, (DWORD)(qwParam >> 32));
        }
        m_vecItems.push_back(pItem);
    }
}
