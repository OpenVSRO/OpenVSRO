#include "CRefAccessPermissionOfShop.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "RefShopLookups.h"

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
    // BUG(CL-SHOP-NULLDEREF): the shop lookup result is dereferenced without a null check.
    m_Data.nShopID = g_GlobalDataManager.FindShopByName(strToken)->GetData()->nID;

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
