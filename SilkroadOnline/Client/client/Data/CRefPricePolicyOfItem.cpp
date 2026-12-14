#include "client/Data/CRefPricePolicyOfItem.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "client/Data/RefShopLookups.h"

// 0x981B40: vftable, then zero the id, package id, payment device and both cost fields. The +0C
// alignment gap is left untouched (quirk).
CRefPricePolicyOfItem::CRefPricePolicyOfItem()
{
    m_Data.nID = 0;
    m_Data.nPackageID = 0;
    m_Data.nPaymentDevice = 0;
    m_Data.llPreviousCost = 0;
    m_Data.llCost = 0;
}

// 0x981B60
CRefPricePolicyOfItem::~CRefPricePolicyOfItem()
{
}

// 0x981B70
SRefPricePolicyOfItem* CRefPricePolicyOfItem::GetData()
{
    return &m_Data;
}

// 0x981BA0
int CRefPricePolicyOfItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefPackageItemData* pFound = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pFound ? pFound->GetData()->nID : 0;

    m_Data.nPaymentDevice = pLine->ReadInt(NULL, true);
    // quirk: the previous cost is a 32-bit ReadInt sign-extended into the __int64; only the cost
    // is a true 64-bit read.
    m_Data.llPreviousCost = (int)pLine->ReadInt(NULL, true);
    m_Data.llCost = pLine->ReadInt64(NULL, true);

    // quirk: four (value, description) pairs follow on the line but are read and discarded -- this
    // record keeps no param/desc columns.
    for (int i = 0; i < 4; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }

    return m_Data.nPackageID;
}
