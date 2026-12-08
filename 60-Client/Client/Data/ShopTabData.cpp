#include "ShopTabData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x95F1E0
CShopTabData::CShopTabData()
{
}

// 0x95F0B0
CShopTabData::~CShopTabData()
{
}

// 0x95F020
SShopTabRecord* CShopTabData::GetData()
{
    return &m_Data;
}

// 0x95F0C0
int CShopTabData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.nGroupID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    return m_Data.nID;
}
