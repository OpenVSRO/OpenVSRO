#include "client/Data/CRefRewardPolicyToBuyScrapItem.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"

// 0x981EE0
CRefRewardPolicyToBuyScrapItem::CRefRewardPolicyToBuyScrapItem()
{
}

// 0x981EC0
CRefRewardPolicyToBuyScrapItem::~CRefRewardPolicyToBuyScrapItem()
{
}

// 0x981F30
SRefRewardPolicyToBuyScrapItem* CRefRewardPolicyToBuyScrapItem::GetData()
{
    return &m_Data;
}

// 0x981CE0
int CRefRewardPolicyToBuyScrapItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    for (int i = 0; i < 5; ++i)
        m_Data.abyCond[i] = (BYTE)pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    SObjectDefinition* pFound = g_GlobalDataManager.FindObjectRecordByCodeName(strToken);
    m_Data.nItemID = pFound ? pFound->dwID : 0;

    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.nValue = pLine->ReadInt(NULL, true);

    for (int i = 0; i < 4; ++i)
    {
        m_Data.anParam[i] = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_Data.astrParamDesc[i], strToken.c_str(), REFDATA_FOLDER_NONE);
    }

    return m_Data.nItemID;
}
