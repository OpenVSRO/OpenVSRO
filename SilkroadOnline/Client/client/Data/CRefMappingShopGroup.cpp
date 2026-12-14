#include "client/Data/CRefMappingShopGroup.h"

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "client/Data/RefShopLookups.h"         // g_GlobalDataManager (the shop finders)
#include "client/Data/CRefShopGroupData.h"
#include "client/Data/CRefShopdata.h"

// 0x980730. An unknown group or shop code name gives the id 0xFFFF / -1, which the loader skips
// (the original reads through the NULL record).
WORD CRefMappingShopGroup::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    nService = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    CRefShopGroupData* pGroup = g_GlobalDataManager.FindShopGroupByName(strToken);
    wGroupID = pGroup ? pGroup->GetData()->wGroupID : 0xFFFF;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(strToken);
    nShopID = pShop ? pShop->GetData()->nID : -1;
    return wGroupID;
}
