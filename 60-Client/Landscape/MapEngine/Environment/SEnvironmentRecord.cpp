#include "GFXFileManager/JArchiveFm.h"          // CJArchiveFm (winsock2.h before windows.h)
#include "SEnvironmentRecord.h"

namespace
{
    // Writing: a DWORD length (lstrlenA), then the characters.
    void WriteText(CJArchiveFm& ar, const char* pszText)
    {
        int nLength = lstrlenA(pszText);
        ar.Write(reinterpret_cast<const char*>(&nLength), sizeof(nLength));
        ar.Write(pszText, nLength);
    }
}

// 0xA1B650
void SEnvironmentRecord::Serialize(CJArchiveFm& ar, DWORD dwVersion)
{
    if ( ar.m_bWrite )
    {
        WriteText(ar, strName.c_str());
        WriteText(ar, achText1C);
        WriteText(ar, achText44);
        trackSunColor.Serialize(ar);
        trackSkyTopColor.Serialize(ar);
        trackLightDiffuse.Serialize(ar);
        trackLightAmbient.Serialize(ar);
        trackSunGlowColor.Serialize(ar);
        trackTerrainColor.Serialize(ar);
        trackTerrainColor2.Serialize(ar);
        trackSunGlowSize.Serialize(ar);
        trackSkyGradient.Serialize(ar);
        trackFogColor.Serialize(ar);
        trackFogStart.Serialize(ar);
        trackFogEnd.Serialize(ar);
        trackCloudAlpha.Serialize(ar);
        trackSkyHorizonColor.Serialize(ar);
        trackObjectColor.Serialize(ar);
        trackStarIntensity.Serialize(ar);
        return;
    }

    // The default keys of the tracks older files lack.
    const float avOne[3]  = { 1.0f, 1.0f, 1.0f };
    const float avZero[3] = { 0.0f, 0.0f, 0.0f };
    const float fOne = 1.0f;

    ar.ReadString(strName);     // the out-of-line copy 0xA09210
    // BUG(CL-1069): the lengths are not checked against the 40-character texts, and the second text is
    // not terminated.
    UINT nLength;
    ar.ReadValue(nLength);
    ar.Read(achText1C, nLength);
    achText1C[nLength] = 0;
    ar.ReadValue(nLength);
    ar.Read(achText44, nLength);

    trackSunColor.Serialize(ar);
    trackSkyTopColor.Serialize(ar);
    trackLightDiffuse.Serialize(ar);
    trackLightAmbient.Serialize(ar);
    trackSunGlowColor.Serialize(ar);
    trackTerrainColor.Serialize(ar);
    if ( dwVersion < VERSION_1003 )
    {
        trackTerrainColor2.InsertKey(0.0f, avZero);
        trackTerrainColor2.InsertKey(1.0f, avZero);
    }
    else
    {
        trackTerrainColor2.Serialize(ar);
    }
    trackSunGlowSize.Serialize(ar);
    trackSkyGradient.Serialize(ar);
    trackFogColor.Serialize(ar);
    trackFogStart.Serialize(ar);
    trackFogEnd.Serialize(ar);
    if ( dwVersion < VERSION_1001 )
    {
        trackCloudAlpha.InsertKey(0.0f, &fOne);
        trackCloudAlpha.InsertKey(1.0f, &fOne);
    }
    else
    {
        trackCloudAlpha.Serialize(ar);
    }
    if ( dwVersion >= VERSION_1002 )
    {
        trackSkyHorizonColor.Serialize(ar);
        trackObjectColor.Serialize(ar);
        trackStarIntensity.Serialize(ar);
        return;
    }
    trackSkyHorizonColor.InsertKey(0.0f, avOne);
    trackSkyHorizonColor.InsertKey(1.0f, avOne);
    trackObjectColor.InsertKey(0.0f, avOne);
    trackObjectColor.InsertKey(1.0f, avOne);
    trackStarIntensity.InsertKey(0.0f, &fOne);
    trackStarIntensity.InsertKey(1.0f, &fOne);
}
