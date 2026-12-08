#include "GameWorldData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x7533E0
SGameWorldData::SGameWorldData()
{
}

// 0x753400: the code name goes through a local string (assign(str, 0, npos), 0x46ED50); the
// config group code name is read straight into the member.
WORD SGameWorldData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    wID = (WORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strWorldCodeName.assign(strToken, 0, LWString::npos);
    byType = (BYTE)pLine->ReadInt(NULL, true);
    wWorldMaxCount = (WORD)pLine->ReadInt(NULL, true);
    wWorldMaxUserCount = (WORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strConfigGroupCodeName, pSeparators, true, false);
    return wID;
}
