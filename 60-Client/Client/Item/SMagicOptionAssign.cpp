#include "SMagicOptionAssign.h"

#include <wchar.h>                                  // wcscmp

#include "gfxmainframe/String/StringProcessW.h"        // CStringProcessW (ReadInt / ReadToken)
#include "gfxmainframe/String/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "Client/Data/RefDataString.h"                   // SetRefDataString

// 0x97ACC0
BOOL SMagicOptionAssign::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    for (int i = 0; i < 3; ++i)
        abyKey[i] = (BYTE)pLine->ReadInt(NULL, true);

    LWString strToken;
    while (pLine->m_nPos < pLine->m_nLen)
    {
        pLine->ReadToken(&strToken, pSeparators, true, false);
        if (strToken.empty() || wcscmp(strToken.c_str(), L"xxx") == 0)
            continue;
        LWString strOption;
        SetRefDataString(&strOption, strToken.c_str(), REFDATA_FOLDER_NONE);
        listOptions.push_back(strOption);
    }
    return TRUE;
}
