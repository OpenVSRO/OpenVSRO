#include "CRefConditionToSellPackageItem.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "RefShopLookups.h"

// 0x980460: vftable only; the four astrParamDesc default-construct, scalars stay uninitialised.
CRefConditionToSellPackageItem::CRefConditionToSellPackageItem()
{
}

// 0x980440
CRefConditionToSellPackageItem::~CRefConditionToSellPackageItem()
{
}

// 0x9802B0
int CRefConditionToSellPackageItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): package lookup result dereferenced without a null check.
    m_Data.nPackageID = g_GlobalDataManager.FindPackageByName(strToken)->GetData()->nID;

    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.nValue = pLine->ReadInt(NULL, true);

    for (int i = 0; i < 4; ++i)
    {
        m_Data.anParam[i] = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_Data.astrParamDesc[i], strToken.c_str(), REFDATA_FOLDER_NONE);
    }

    return m_Data.nPackageID;
}
