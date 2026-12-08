#include "SkillGroupData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"
#include "Client/Util/StringConvert.h"

// 0x96F060
CSkillGroupData::CSkillGroupData()
{
}

// 0x96EEB0
CSkillGroupData::~CSkillGroupData()
{
}

// 0x96EEC0: MasteryID is parsed as a float and truncated (fistp with the chop control word).
DWORD CSkillGroupData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.wMasteryID = (WORD)pLine->ReadFloat(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.wRow = (WORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strDescStrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strIcon, WideToLString(strToken).c_str(), REFDATA_FOLDER_ICON);
    return MAKELONG(m_Data.wRow, m_Data.wMasteryID);
}
