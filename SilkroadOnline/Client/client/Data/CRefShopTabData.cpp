#include "client/Data/CRefShopTabData.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"
#include "EngineCommon/MemPoolManager.h"    // MemCacheAlloc / MemCacheFree
#include <new>                              // placement new
#include "client/CSOPackageItem.h"

// 0x985960: vftable; both code-name strings default-construct empty; the goods vector is sized to
// 240 NULL slots (the original follows resize with a redundant explicit zero-fill, dropped here).
CRefShopTabData::CRefShopTabData()
{
    m_Data.vecGoods.resize(240, NULL);
}

// 0x9857F0: delete every goods item still present, then release the vector buffer; the two strings
// destruct inline afterwards.
CRefShopTabData::~CRefShopTabData()
{
    for (size_t i = 0; i < m_Data.vecGoods.size(); ++i)
    {
        CSOPackageItem* pItem = m_Data.vecGoods[i];
        if (pItem)
        {
            // The deleting destructor (slot 2, flags 1): ~CSOPackageItem, then MemCacheFree.
            pItem->~CSOPackageItem();
            MemCacheFree(pItem);
        }
    }
    m_Data.vecGoods.clear();
}

// 0x985A30
SRefShopTabData* CRefShopTabData::GetData()
{
    return &m_Data;
}

// 0x985060
int CRefShopTabData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefShopTabGroupData* pGroup = g_GlobalDataManager.FindShopTabGroupByName(strToken);
    m_Data.nRefTabID = pGroup ? pGroup->GetData()->nID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);

    return m_Data.nID;
}

// 0x985590
void CRefShopTabData::SetGoodsSlot(CRefPackageItemData* pPackage, BYTE bySlot)
{
    void* pBlock = MemCacheAlloc(sizeof(CSOPackageItem));
    CSOPackageItem* pItem = pBlock ? new (pBlock) CSOPackageItem : NULL;

    // Not in the original (fix): the original did not check the allocation (or the package); the slot keeps
    // what it had then.
    if (!pItem || !pPackage)
        return;
    pItem->SelectPackage((DWORD)pPackage->GetData()->nID);
    pItem->BuildItems();

    // quirk: an item already in this slot is overwritten without being freed (leak).
    m_Data.vecGoods[bySlot] = pItem;
}
