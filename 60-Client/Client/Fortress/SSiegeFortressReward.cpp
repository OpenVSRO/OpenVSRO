#include "SSiegeFortressReward.h"

#include <string.h>                                 // memset

#include "gfxmainframe/String/StringProcessW.h"        // CStringProcessW (ReadInt / ReadToken)
#include "gfxmainframe/String/StringSeparatorsW.h"     // STRING_SEPARATORS_W

// 0x62AB30
SSiegeFortressReward::SSiegeFortressReward()
{
    Reset();
}

// 0x62AB00
void SSiegeFortressReward::Reset()
{
    memset(adwHead00, 0, sizeof(adwHead00));
    memset(anValue1C, 0, sizeof(anValue1C));
    wRegionID = 0;
    wPad2E = 0;
    nX = 0;
    nY = 0;
    nZ = 0;
    strFortressCodeName.clear();
    strCodeName.clear();
}

// 0x62ABA0
void SSiegeFortressReward::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strFortressCodeName.assign(strToken, 0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strCodeName.assign(strToken, 0, LWString::npos);
    for (int i = 0; i < 4; ++i)
        anValue1C[i] = pLine->ReadInt(NULL, true);
}

// 0x62A9F0
void SSiegeFortressReward::SetWorldPosition(WORD wRegion, int nPosX, int nPosY, int nPosZ)
{
    wRegionID = wRegion;
    nX = nPosX;
    nY = nPosY;
    nZ = nPosZ;
}
