#include "client/Data/CRefRewardPolicyToSellPackageItem.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"

// 0x9820F0
CRefRewardPolicyToSellPackageItem::CRefRewardPolicyToSellPackageItem()
{
}

// 0x9820D0
CRefRewardPolicyToSellPackageItem::~CRefRewardPolicyToSellPackageItem()
{
}

// 0x982140
SRefRewardPolicyToSellPackageItem* CRefRewardPolicyToSellPackageItem::GetData()
{
    return &m_Data;
}

// 0x981F40
int CRefRewardPolicyToSellPackageItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefPackageItemData* pFound = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pFound ? pFound->GetData()->nID : 0;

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
