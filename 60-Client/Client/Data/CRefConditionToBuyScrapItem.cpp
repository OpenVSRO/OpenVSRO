#include "CRefConditionToBuyScrapItem.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "RefShopLookups.h"

// 0x980250
CRefConditionToBuyScrapItem::CRefConditionToBuyScrapItem()
{
}

// 0x980210 (the original dtor decompiles with a this==-4 branch: an array-dtor artifact, not logic)
CRefConditionToBuyScrapItem::~CRefConditionToBuyScrapItem()
{
}

// 0x9802A0
SRefConditionToBuyScrapItem* CRefConditionToBuyScrapItem::GetData()
{
    return &m_Data;
}

// 0x980030
int CRefConditionToBuyScrapItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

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
