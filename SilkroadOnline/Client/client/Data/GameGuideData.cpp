#include "client/Data/GameGuideData.h"

#include "gfx/gfxmainframe/StringProcessW.h"

// 0x977CF0
CGameGuideData::CGameGuideData()
{
}

// 0x977B50
CGameGuideData::~CGameGuideData()
{
}

// 0x977030
SGameGuideRecord* CGameGuideData::GetData()
{
    return &m_Data;
}

// 0x978020: discard the code-name column; retain the content and title text keys.
DWORD CGameGuideData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.dwID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.byColumn4 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.dwColumn5 = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strColumn6.assign(strToken, 0, LWString::npos);   // 0x9780CF: object +0x10
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strTitleStrID.assign(strToken, 0, LWString::npos); // 0x9780F1: object +0x2C
    return m_Data.dwID;
}
