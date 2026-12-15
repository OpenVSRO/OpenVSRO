#include "client/Data/CRefAccessPermissionOfShop.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"

// 0x97FFE0: vftable only; the four astrParamDesc default-construct. Scalar fields are left
// uninitialised, matching the original ctor.
CRefAccessPermissionOfShop::CRefAccessPermissionOfShop()
{
}

// 0x97FFC0: the four astrParamDesc destruct inline.
CRefAccessPermissionOfShop::~CRefAccessPermissionOfShop()
{
}

// 0x97FE30
int CRefAccessPermissionOfShop::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the shop lookup without a null check; an unknown
    // shop gives ID 0.
    CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(strToken);
    m_Data.nShopID = pShop ? pShop->GetData()->nID : 0;

    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.nValue = pLine->ReadInt(NULL, true);

    for (int i = 0; i < 4; ++i)
    {
        m_Data.anParam[i] = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_Data.astrParamDesc[i], strToken.c_str(), REFDATA_FOLDER_NONE);
    }

    return m_Data.nShopID;
}
