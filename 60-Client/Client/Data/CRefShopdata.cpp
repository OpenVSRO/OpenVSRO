#include "CRefShopdata.h"

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "RefDataString.h"               // SetRefDataString

namespace
{
    // The (int, text) column pairs after the code name (read and dropped).
    const int REFSHOP_DROPPED_PAIRS = 4;
}

// 0x983890
CRefShopdata::CRefShopdata()
{
}

// 0x982F70
CRefShopdata::~CRefShopdata()
{
}

// 0x983000
int CRefShopdata::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    m_Data.nID      = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    for (int i = 0; i < REFSHOP_DROPPED_PAIRS; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }
    return m_Data.nID;
}

// 0x983A60
void CRefShopdata::AddTabGroup(CRefShopTabGroupData* pTabGroup)
{
    m_Data.vecTabGroups.push_back(pTabGroup);
}
