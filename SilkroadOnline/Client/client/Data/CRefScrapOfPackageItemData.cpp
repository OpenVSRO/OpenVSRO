#include "client/Data/CRefScrapOfPackageItemData.h"

#include <string.h>                 // memset

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/Data/RefShopLookups.h"

// 0x982410: vftable, strText default-constructs empty, the 12-entry __int64 array is zeroed. Every
// other scalar is left uninitialised, matching the original ctor.
CRefScrapOfPackageItemData::CRefScrapOfPackageItemData()
{
    memset(m_Data.allV, 0, sizeof(m_Data.allV));
}

// 0x9823C0: strText destructs inline.
CRefScrapOfPackageItemData::~CRefScrapOfPackageItemData()
{
}

// 0x9824E0
int CRefScrapOfPackageItemData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefPackageItemData* pFound = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pFound ? pFound->GetData()->nID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordByCodeName(strToken);
    if (!pItem)
        return 0;   // quirk: item lookup failed -> record is left half-filled and the line unread.
    m_Data.nScrapItemID = pItem->dwID;

    m_Data.byField = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.llA = pLine->ReadInt64(NULL, true);
    m_Data.nB = pLine->ReadInt(NULL, true);
    m_Data.byC = (BYTE)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 12; ++i)
        m_Data.allV[i] = pLine->ReadInt64(NULL, true);

    pLine->ReadInt(NULL, true);     // one more numeric column, read and discarded

    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (strToken != L"xxx")         // "xxx" means empty -> leave strText untouched
        m_Data.strText = strToken;

    return m_Data.nScrapItemID;
}
