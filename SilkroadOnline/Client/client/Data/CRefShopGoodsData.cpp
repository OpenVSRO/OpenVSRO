#include "client/Data/CRefShopGoodsData.h"

#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "client/Data/RefShopLookups.h"         // g_GlobalDataManager (the shop finders)
#include "client/Data/CRefShopTabData.h"        // SRefShopTabData
#include "client/Data/CRefPackageItemData.h"
#include "client/CSOPackageItem.h"
#include <new>                                  // placement new

namespace
{
    // The (int, text) column pairs after the slot (read and dropped).
    const int REFSHOPGOODS_DROPPED_PAIRS = 4;
}

// 0x983A70. The record is left to ParseRecord.
CRefShopGoodsData::CRefShopGoodsData()
{
    void* pBlock = MemCacheAlloc(sizeof(CSOPackageItem));
    m_pPackageItem = pBlock ? new (pBlock) CSOPackageItem : NULL;
}

// 0x983AE0
CRefShopGoodsData::~CRefShopGoodsData()
{
    if (m_pPackageItem)
    {
        // The deleting destructor (slot 2, flags 1): ~CSOPackageItem, then MemCacheFree.
        m_pPackageItem->~CSOPackageItem();
        MemCacheFree(m_pPackageItem);
        m_pPackageItem = NULL;
    }
}

// 0x983B70. An unknown tab or package code name gives the id -1, which the loader skips (the
// original reads through the NULL record).
int CRefShopGoodsData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SRefShopTabData* pTab = g_GlobalDataManager.FindShopTabByName(strToken);
    m_Data.nTabID = pTab ? pTab->nID : -1;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    CRefPackageItemData* pPackage = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pPackage ? pPackage->GetData()->nID : -1;
    m_Data.bySlotIndex = (BYTE)pLine->ReadInt(NULL, true);
    for (int i = 0; i < REFSHOPGOODS_DROPPED_PAIRS; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }
    return m_Data.nPackageID;
}

// 0x983B20
void CRefShopGoodsData::InitializeItem()
{
    if (m_pPackageItem)
    {
        m_pPackageItem->SelectPackage((DWORD)m_Data.nPackageID);
        m_pPackageItem->BuildItems();
    }
}
