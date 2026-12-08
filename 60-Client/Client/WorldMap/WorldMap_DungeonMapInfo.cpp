#include "WorldMap_DungeonMapInfo.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "Client/Data/RefDataString.h"
#include "Client/Util/StringConvert.h"

// 0x62C110
CWorldMap_DungeonMapInfo::CWorldMap_DungeonMapInfo()
{
}

// 0x62C100
CWorldMap_DungeonMapInfo::~CWorldMap_DungeonMapInfo()
{
}

// 0x62C360 (folded body)
SWorldMapDungeonData* CWorldMap_DungeonMapInfo::GetData()
{
    return &m_Data;
}

// 0x62C170
int CWorldMap_DungeonMapInfo::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strNameCode = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strName = strToken;
    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byFloor = (BYTE)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 9; ++i)
        m_Data.anArea[i] = pLine->ReadInt(NULL, true);
    m_Data.fScale = pLine->ReadFloat(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strTexture, WideToLString(strToken).c_str(), REFDATA_FOLDER_NONE);
    m_Data.nLinkID = pLine->ReadInt(NULL, true);
    return m_Data.nID;
}
