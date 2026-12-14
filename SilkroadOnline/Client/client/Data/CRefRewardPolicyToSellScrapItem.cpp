#include "client/Data/CRefRewardPolicyToSellScrapItem.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"

// 0x982300
CRefRewardPolicyToSellScrapItem::CRefRewardPolicyToSellScrapItem()
{
}

// 0x9822E0
CRefRewardPolicyToSellScrapItem::~CRefRewardPolicyToSellScrapItem()
{
}

// 0x982150
int CRefRewardPolicyToSellScrapItem::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // quirk: this "SellScrap" record resolves its code name against the PACKAGE map (0x926880),
    // not an item map. Not in the original (fix): the original dereferenced the lookup without a null check; an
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
