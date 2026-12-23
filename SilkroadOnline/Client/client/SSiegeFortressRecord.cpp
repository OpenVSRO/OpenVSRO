#include "client/SSiegeFortressRecord.h"

#include "gfx/gfxmainframe/StringProcessW.h"       // CStringProcessW (ReadInt / ReadToken)
#include "gfx/gfxmainframe/StringSeparatorsW.h"    // STRING_SEPARATORS_W
#include "client/RefDataString.h"                  // SetRefDataString
#include "client/StringConvert.h"                  // WideToLString

// 0x750620
DWORD SSiegeFortressRecord::ReadRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    dwID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strCodeName.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strText3C.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strNameStrID.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strText74.assign(strToken, 0, LWString::npos);
    byValue90 = (BYTE)pLine->ReadInt(NULL, true);
    wValue92 = (WORD)pLine->ReadInt(NULL, true);
    byValue94 = (BYTE)pLine->ReadInt(NULL, true);
    byValue95 = (BYTE)pLine->ReadInt(NULL, true);
    wValue96 = (WORD)pLine->ReadInt(NULL, true);
    dwValue98 = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&strText9C, WideToLString(strToken).c_str(), REFDATA_FOLDER_ICON);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strText20.assign(strToken, 0, LWString::npos);
    return dwID;
}
