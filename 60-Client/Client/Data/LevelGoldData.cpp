#include "LevelGoldData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x97AB80
CLevelGoldData::CLevelGoldData()
{
}

// 0x97AB90
CLevelGoldData::~CLevelGoldData()
{
}

// 0x97ABE0
SLevelGoldRecord* CLevelGoldData::GetData()
{
    return &m_Data;
}

// 0x97ABA0
BYTE CLevelGoldData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_Data.byLevel = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.dwGold = pLine->ReadInt(NULL, true);
    m_Data.dwColumn3 = pLine->ReadInt(NULL, true);
    return m_Data.byLevel;
}
