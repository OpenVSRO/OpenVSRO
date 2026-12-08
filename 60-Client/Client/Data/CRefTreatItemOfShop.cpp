#include "CRefTreatItemOfShop.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "RefShopLookups.h"

// 0x986940
CRefTreatItemOfShop::CRefTreatItemOfShop()
{
}

// 0x986920
CRefTreatItemOfShop::~CRefTreatItemOfShop()
{
}

// 0x986700
int CRefTreatItemOfShop::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): shop lookup result dereferenced without a null check.
    m_Data.nShopID = g_GlobalDataManager.FindShopByName(strToken)->GetData()->nID;

    for (int i = 0; i < 5; ++i)
        m_Data.abyCond[i] = (BYTE)pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): item lookup result dereferenced without a null check.
    m_Data.nItemID = g_GlobalDataManager.FindObjectRecordByCodeName(strToken)->dwID;

    m_Data.byFlag = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.nValue = pLine->ReadInt(NULL, true);

    for (int i = 0; i < 4; ++i)
    {
        m_Data.anParam[i] = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_Data.astrParamDesc[i], strToken.c_str(), REFDATA_FOLDER_NONE);
    }

    return m_Data.nItemID;
}
