#include "client/Data/CRefMappingShopWithTabData.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "client/Data/RefShopLookups.h"
#include "client/Data/CRefShopTabGroupData.h"    // FindShopTabGroupByName

// 0x980840
CRefMappingShopWithTabData::CRefMappingShopWithTabData()
{
}

// 0x980850
CRefMappingShopWithTabData::~CRefMappingShopWithTabData()
{
}

// 0x980860
SRefMappingShopWithTabData* CRefMappingShopWithTabData::GetData()
{
    return &m_Data;
}

// 0x980890
int CRefMappingShopWithTabData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(strToken);
    m_Data.nShopID = pShop ? pShop->GetData()->nID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefShopTabGroupData* pTab = g_GlobalDataManager.FindShopTabGroupByName(strToken);
    m_Data.nTabID = pTab ? pTab->GetData()->nID : 0;

    return m_Data.nShopID;
}
