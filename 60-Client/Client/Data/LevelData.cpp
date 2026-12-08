#include "LevelData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x97AA90
CLevelData::CLevelData()
{
}

// 0x97AAA0
CLevelData::~CLevelData()
{
}

// 0x97AB50
SLevelRecord* CLevelData::GetData()
{
    return &m_Data;
}

// 0x97AAB0: column 6 (GUST_Mob_Exp) goes to +28, columns 7..9 to +1C..+24.
BYTE CLevelData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_Data.byLvl = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.nExp_C = pLine->ReadInt64(NULL, true);
    m_Data.nExp_M = pLine->ReadInt(NULL, true);
    m_Data.nCost_M = pLine->ReadInt(NULL, true);
    m_Data.nCost_ST = pLine->ReadInt(NULL, true);
    m_Data.nGUST_Mob_Exp = pLine->ReadInt(NULL, true);
    m_Data.nJobExp_Trader = pLine->ReadInt(NULL, true);
    m_Data.nJobExp_Robber = pLine->ReadInt(NULL, true);
    m_Data.nJobExp_Hunter = pLine->ReadInt(NULL, true);
    return m_Data.byLvl;
}
