#include "WorldMap_MapInfo.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "Client/Data/RefDataString.h"
#include "Client/Util/StringConvert.h"

// 0x96F610
CWorldMap_MapInfo::CWorldMap_MapInfo()
{
}

// 0x96F600
CWorldMap_MapInfo::~CWorldMap_MapInfo()
{
}

// 0x96F680
int CWorldMap_MapInfo::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    m_Data.byType = (BYTE)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strName = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strTexture, WideToLString(strToken).c_str(), REFDATA_FOLDER_NONE);
    int* pnValue = &m_Data.nTextureWidth;
    for (int i = 0; i < 14; ++i)
        pnValue[i] = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strOption1 = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.strOption2 = strToken;
    return m_Data.nID;
}
