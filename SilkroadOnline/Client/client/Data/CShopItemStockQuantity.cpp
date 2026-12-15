#include "client/Data/CShopItemStockQuantity.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "client/Data/RefShopLookups.h"

// 0x986DD0
CShopItemStockQuantity::CShopItemStockQuantity()
{
}

// 0x986DE0
CShopItemStockQuantity::~CShopItemStockQuantity()
{
}

// 0x986E20
WORD CShopItemStockQuantity::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefShopGroupData* pGroup = g_GlobalDataManager.FindShopGroupByName(strToken);
    m_Data.wGroupID = pGroup ? pGroup->GetData()->wGroupID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefPackageItemData* pPackage = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pPackage ? pPackage->GetData()->nID : 0;

    m_Data.wQuantity = (WORD)pLine->ReadInt(NULL, true);

    return m_Data.wGroupID;
}
