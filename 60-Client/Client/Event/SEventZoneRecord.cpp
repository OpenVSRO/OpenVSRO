#include "NavMesh_New/RegionManagerBody.h"         // g_pRegionManager (winsock2.h before windows.h)
#include "SEventZoneRecord.h"

#include <string>
#include <wchar.h>                                  // _wcslwr_s

#include "gfxmainframe/String/StringProcessW.h"        // CStringProcessW (ReadInt / ReadToken)
#include "gfxmainframe/String/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "Client/Util/StringConvert.h"                   // WideToLString

// 0x750050 (via 0x750190)
SEventZoneRecord::SEventZoneRecord()
    : pZoneObject(NULL)
{
}

// 0x7501A0. The client's region manager (0x0111A02C) is the shared NavMesh_new one; the name goes to
// it as a plain std::string.
DWORD SEventZoneRecord::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    dwID = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strCodeName.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strZoneType.assign(strToken, 0, LWString::npos);
    nEntryRule = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 4; ++i)
        adwValue40[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 5; ++i)
    {
        pLine->ReadToken(&strToken, pSeparators, true, false);
        astrText50[i].assign(strToken, 0, LWString::npos);
    }

    LWString strLower(strCodeName);
    _wcslwr_s(const_cast<wchar_t*>(strLower.c_str()), strLower.size() + 1);
    LString strNarrow = WideToLString(strLower);
    std::string strZoneName(strNarrow.c_str());
    pZoneObject = g_pRegionManager->CreateZoneObject(dwID, &strZoneName, 1);   // slot 9
    return dwID;
}
