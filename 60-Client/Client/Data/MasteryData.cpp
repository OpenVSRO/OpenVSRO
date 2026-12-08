#include "MasteryData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "Client/Util/StringConvert.h"

// 0x95F250
CMasteryData::CMasteryData()
{
}

// 0x95F240
CMasteryData::~CMasteryData()
{
}

// 0x95F230
SMasteryRecord* CMasteryData::GetData()
{
    return &m_Data;
}

// 0x95F2D0
int CMasteryData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->SkipTo(L'\t', true);       // to the "Mastery Name - Do Not Use" column
    pLine->SkipTo(L'\t', true);       // over it
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strNameCode = strToken;
    m_Data.nGroupNum = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strDescriptionID = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strTabNameCode = strToken;
    m_Data.nTabID = pLine->ReadInt(NULL, true);
    m_Data.bySkillToolTipType = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byWeaponType[0] = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byWeaponType[1] = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byWeaponType[2] = (BYTE)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    WideToMulti(strToken.c_str(), &m_Data.strIcon);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    WideToMulti(strToken.c_str(), &m_Data.strFocusIcon);
    return m_Data.nID;
}
