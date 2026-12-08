#include "ShopGroupData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x95EDF0
CShopGroupData::CShopGroupData()
{
}

// 0x95ECD0
CShopGroupData::~CShopGroupData()
{
}

// 0x95EC40
SShopGroupRecord* CShopGroupData::GetData()
{
    return &m_Data;
}

// 0x95ECE0
int CShopGroupData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    return m_Data.nID;
}
