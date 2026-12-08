#include "CShopItemData.h"

#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "Client/Item/CSOItem.h"
#include "RefShopLookups.h"         // g_GlobalDataManager.GetItemData
#include <new>                                  // placement new

namespace
{
    // The plain columns after the ones the record keeps (read and dropped).
    const int SHOPITEM_DROPPED_COLUMNS = 7;
}

// 0x95EE40
CShopItemData::CShopItemData()
{
    void* pMemory = MemCacheAlloc(sizeof(CSOItem));
    m_pItem = pMemory ? new (pMemory) CSOItem : NULL;
}

// 0x95EEB0
CShopItemData::~CShopItemData()
{
    if (m_pItem)
    {
        // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
        m_pItem->~CSOItem();
        MemCacheFree(m_pItem);
        m_pItem = NULL;
    }
}

// 0x95EEE0
DWORD CShopItemData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* /*pSeparators*/)
{
    m_Data.nTabID      = pLine->ReadInt(NULL, true);
    m_Data.dwRefItemID = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 5; ++i)
        m_Data.anValue08[i] = pLine->ReadInt(NULL, true);
    m_Data.nOptLevel   = pLine->ReadInt(NULL, true);
    for (int i = 0; i < SHOPITEM_DROPPED_COLUMNS; ++i)
        pLine->ReadInt(NULL, true);
    return m_Data.dwRefItemID;
}

// 0x95EF90. The record of an unknown item is dereferenced (GetItemData asserts and returns NULL);
// the second lookup is the item's own (GetRefObjData, NULL for item 0); the quantity is the stack size.
void CShopItemData::InitializeItem()
{
    if (!m_pItem)
        return;
    m_pItem->SetRefItemId(m_Data.dwRefItemID);
    m_pItem->SetOptLevel((BYTE)m_Data.nOptLevel);
    m_pItem->ApplyAllStatRolls(g_GlobalDataManager.GetItemData(m_Data.dwRefItemID)->wTypeBits);
    m_pItem->SetQuantity(m_pItem->GetRefObjData()->dwExt1C0);
    m_pItem->m_bValid = 1;
}
