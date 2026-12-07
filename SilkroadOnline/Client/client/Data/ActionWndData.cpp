#include "client/Data/ActionWndData.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/StringConvert.h"

// 0x976E10
CActionWndData::CActionWndData()
{
}

// 0x976E00
CActionWndData::~CActionWndData()
{
}

// 0x976D70
SActionWndRecord* CActionWndData::GetData()
{
    return &m_Data;
}

// 0x976E60: discard the display name, retain the UIIT key, then read the icon and slot.
DWORD CActionWndData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.dwID = pLine->ReadInt(NULL, true);
    m_Data.dwEnable = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strUIITStrID.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    WideToMulti(strToken.c_str(), &m_Data.strIconPath);
    m_Data.dwSlotTab = pLine->ReadInt(NULL, true);
    m_Data.dwSlotIndex = pLine->ReadInt(NULL, true);
    return m_Data.dwID;
}
