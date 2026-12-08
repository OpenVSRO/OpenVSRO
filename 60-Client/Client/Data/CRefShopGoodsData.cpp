#include "CRefShopGoodsData.h"

#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "RefShopLookups.h"         // g_GlobalDataManager (the shop finders)
#include "CRefShopTabData.h"        // SRefShopTabData
#include "CRefPackageItemData.h"
#include "Client/Item/CSOPackageItem.h"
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

// 0x983B70. BUG(CL-1603): an unknown tab or package code name is dereferenced.
int CRefShopGoodsData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.nTabID = g_GlobalDataManager.FindShopTabByName(strToken)->nID;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.nPackageID = g_GlobalDataManager.FindPackageByName(strToken)->GetData()->nID;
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
