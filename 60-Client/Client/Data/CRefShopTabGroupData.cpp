#include "CRefShopTabGroupData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x986580: install the vftable; both code-name strings default-construct empty (size 0, capacity 7)
// and the tab vector constructs empty.
// quirk: the original leaves nService / nID uninitialized here -- ParseRecord always follows -- so we
// deliberately do NOT zero them.
CRefShopTabGroupData::CRefShopTabGroupData()
{
}

// 0x986020: the owned members destruct in reverse (tab vector buffer, then the two strings). The tab
// pointers are NOT deleted: the tabs are owned by the CGlobalDataManager tab map (+0x374).
CRefShopTabGroupData::~CRefShopTabGroupData()
{
}

// 0x9866F0
SRefShopTabGroupData* CRefShopTabGroupData::GetData()
{
    return &m_Data;
}

// 0x986070
int CRefShopTabGroupData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    m_Data.nID = pLine->ReadInt(NULL, true);

    // quirk: one temp wide string is built once and reused for both tokens (the decompiler shows two
    // ReadToken calls into the same buffer).
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);

    return m_Data.nID;
}

// 0x9866E0
void CRefShopTabGroupData::AddTab(CRefShopTabData* pTab)
{
    m_Data.vecTabs.push_back(pTab);
}
