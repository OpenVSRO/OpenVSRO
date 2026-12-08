#include "SMagicOptGroupRecord.h"

#include "gfxmainframe/String/StringProcessW.h"       // CStringProcessW (ReadInt / ReadToken)
#include "gfxmainframe/String/StringSeparatorsW.h"    // STRING_SEPARATORS_W

// 0x97AEB0
DWORD SMagicOptGroupRecord::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    dwID = pLine->ReadInt(NULL, true);
    dwValue20 = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strCodeName, pSeparators, true, false);
    dwValue24 = pLine->ReadInt(NULL, true);
    dwValue28 = pLine->ReadInt(NULL, true);
    dwValue2C = pLine->ReadInt(NULL, true);
    for (int i = 0; i < PARAM_COUNT; ++i)
    {
        adwParam[i] = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&astrParam[i], pSeparators, true, false);
    }
    return dwID;
}
