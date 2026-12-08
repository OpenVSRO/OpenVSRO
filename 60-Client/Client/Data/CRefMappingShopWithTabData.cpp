#include "CRefMappingShopWithTabData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "RefShopLookups.h"
#include "CRefShopTabGroupData.h"    // FindShopTabGroupByName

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
    // BUG(CL-SHOP-NULLDEREF): shop lookup result dereferenced without a null check.
    m_Data.nShopID = g_GlobalDataManager.FindShopByName(strToken)->GetData()->nID;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): tab lookup result dereferenced without a null check.
    m_Data.nTabID = g_GlobalDataManager.FindShopTabGroupByName(strToken)->GetData()->nID;

    return m_Data.nShopID;
}
