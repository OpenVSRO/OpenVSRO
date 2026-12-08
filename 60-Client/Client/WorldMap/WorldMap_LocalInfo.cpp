#include "WorldMap_LocalInfo.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x96F240
CWorldMap_LocalInfo::CWorldMap_LocalInfo()
{
}

// 0x96F230
CWorldMap_LocalInfo::~CWorldMap_LocalInfo()
{
}

// 0x96F4E0
SWorldMapLocalData* CWorldMap_LocalInfo::GetData()
{
    return &m_Data;
}

// 0x96F280
int CWorldMap_LocalInfo::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strNameCode = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strTownName = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strPlaceName = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strMapName = strToken;
    for (int i = 0; i < 8; ++i)
        m_Data.anPlacement[i] = pLine->ReadInt(NULL, true);
    BYTE byRed = (BYTE)pLine->ReadInt(NULL, true);
    BYTE byGreen = (BYTE)pLine->ReadInt(NULL, true);
    BYTE byBlue = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.fScale = 1.0f;
    m_Data.dwColor = 0xFF000000 | (byRed << 16) | (byGreen << 8) | byBlue;
    m_Data.abyFlag[0] = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.abyFlag[1] = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.abyFlag[2] = (BYTE)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strLast = strToken;
    return m_Data.nID;
}
