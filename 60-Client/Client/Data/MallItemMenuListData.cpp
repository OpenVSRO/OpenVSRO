#include "MallItemMenuListData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "Client/Util/StringConvert.h"

// 0x97FD80
CMallItemMenuListData::CMallItemMenuListData()
{
}

// 0x97FBD0
CMallItemMenuListData::~CMallItemMenuListData()
{
}

// 0x97FDE0
SMallItemMenuListRecord* CMallItemMenuListData::GetData()
{
    return &m_Data;
}

// 0x97FBE0
WORD CMallItemMenuListData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.dwID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strColumn3StrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strColumn4StrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    WideToMulti(strToken.c_str(), &m_Data.strColumn5Path);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    WideToMulti(strToken.c_str(), &m_Data.strColumn6Path);
    m_Data.byColumn7 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byColumn8 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byColumn9 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byColumn10 = (BYTE)pLine->ReadInt(NULL, true);
    return (WORD)m_Data.dwID;
}
