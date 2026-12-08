#include "CRefShopGroupData.h"

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "RefDataString.h"               // SetRefDataString
#include "RefShopLookups.h"         // g_GlobalDataManager.FindCharacterDataByCodeName
#include "CCharacterData.h"

namespace
{
    // The (int, text) column pairs after the NPC (read and dropped).
    const int REFSHOPGROUP_DROPPED_PAIRS = 4;
}

// 0x984830
CRefShopGroupData::CRefShopGroupData()
    : nService(0)
    , wGroupID(0)
    , bItemMall(0)
{
}

// 0x984280
CRefShopGroupData::~CRefShopGroupData()
{
}

// 0x9842E0. BUG(CL-1603): an unknown NPC code name is dereferenced.
WORD CRefShopGroupData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    nService = pLine->ReadInt(NULL, true);
    wGroupID = (WORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (strToken.compare(0, strToken.size(), L"xxx", 3) != 0)
        dwNpcID = g_GlobalDataManager.FindCharacterDataByCodeName(strToken)->GetRecord()->dwID;
    else
        dwNpcID = 0;
    if (!dwNpcID && strCodeName.compare(0, strCodeName.size(), L"GROUP_MALL", 10) == 0)
        bItemMall = 1;

    for (int i = 0; i < REFSHOPGROUP_DROPPED_PAIRS; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }
    return wGroupID;
}

// 0x984990
void CRefShopGroupData::AddShop(CRefShopdata* pShop)
{
    vecShops.push_back(pShop);
}
