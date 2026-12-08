#include "TeleportData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x976B90
CTeleportData::CTeleportData()
{
    m_dwLinkCount = 0;
}

// 0x976AC0: both containers are cleared in the body and once more by their destructors.
CTeleportData::~CTeleportData()
{
    m_mapLinkTarget.clear();
    m_listLinkKey.clear();
}

// 0x976790
STeleportRecord* CTeleportData::GetData()
{
    return &m_Data;
}

// 0x9767A0
LMap<DWORD, DWORD>::Type* CTeleportData::GetLinkTargets()
{
    return &m_mapLinkTarget;
}

// 0x9767B0
DWORD CTeleportData::GetLinkCount()
{
    return m_dwLinkCount;
}

// 0x976840: the last two columns read (1 / 0 in the file) are dropped.
int CTeleportData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.nAssocRefObjID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strZoneName, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.wGenRegionID = (WORD)pLine->ReadInt(NULL, true);
    m_Data.nGenPosX = pLine->ReadInt(NULL, true);
    m_Data.nGenPosY = pLine->ReadInt(NULL, true);
    m_Data.nGenPosZ = pLine->ReadInt(NULL, true);
    m_Data.nGenAreaRadius = pLine->ReadInt(NULL, true);
    pLine->ReadInt(NULL, true);
    pLine->ReadInt(NULL, true);
    return m_Data.nID;
}

// 0x9769C0
void CTeleportData::AddLink(DWORD dwTargetID, int nLinkKey)
{
    m_mapLinkTarget.insert(LMap<DWORD, DWORD>::Type::value_type(m_dwLinkCount, dwTargetID));
    m_listLinkKey.push_back(nLinkKey);
    ++m_dwLinkCount;
}

// 0x976A30
int CTeleportData::GetLinkKey(int nIndex)
{
    int i = 0;
    for (LList<int>::Type::iterator it = m_listLinkKey.begin(); it != m_listLinkKey.end(); ++it, ++i)
    {
        if (nIndex == i)
            return *it;
    }
    return -1;
}

// 0x976A80
DWORD CTeleportData::GetLinkTarget(DWORD dwIndex)
{
    return m_mapLinkTarget.find(dwIndex)->second;
}
