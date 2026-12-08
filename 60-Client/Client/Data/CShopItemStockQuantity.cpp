#include "CShopItemStockQuantity.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "RefShopLookups.h"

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
    // BUG(CL-SHOP-NULLDEREF): mapping lookup result dereferenced without a null check.
    m_Data.wGroupID = g_GlobalDataManager.FindShopGroupByName(strToken)->GetData()->wGroupID;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): package lookup result dereferenced without a null check.
    m_Data.nPackageID = g_GlobalDataManager.FindPackageByName(strToken)->GetData()->nID;

    m_Data.wQuantity = (WORD)pLine->ReadInt(NULL, true);

    return m_Data.wGroupID;
}
