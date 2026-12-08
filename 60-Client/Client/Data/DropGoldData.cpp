#include "DropGoldData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x976FA0
CDropGoldData::CDropGoldData()
{
}

// 0x976FB0
CDropGoldData::~CDropGoldData()
{
}

// 0x977000
SDropGoldRecord* CDropGoldData::GetData()
{
    return &m_Data;
}

// 0x976FC0
int CDropGoldData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_Data.byLevel = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.dwGoldMin = pLine->ReadInt(NULL, true);
    m_Data.dwGoldMax = pLine->ReadInt(NULL, true);
    return m_Data.byLevel;
}
