#pragma once

// SEnvironmentRecord: one environment of environment.ifo (the value of SWorld::m_named67EA
// "m_cEnvironmentList", by id; no RTTI, the name is ours). 0x398 bytes, plain heap: made by
// SWorld::LoadEnvironmentAndObjectInfo (0xA291A0: operator new(0x398), the constructor 0xA24CD0, the
// serialiser 0xA1B650), deleted by SWorld::ResetWorldCaches (0xA26A30: the destructor 0xA08D20, then
// free). A name, two 40-character texts, the group name of the file's group table and the day-time
// key tracks (Catmull-Rom splines of colours / scalars) SWorld::UpdateEnvironment (0xA1BAF0) samples at
// the time of day. The file names none of them: each track is named after the SWorld member it drives.

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"              // LString
#include "client/SCameraVecTrack.h"
#include "client/SCameraScalarTrack.h"

class CJArchiveFm;

struct SEnvironmentRecord
{
    // The environment.ifo versions the serialiser knows (the header's third DWORD byte-swapped: "1001"
    // ...). Older files miss tracks; the serialiser gives those default keys.
    enum
    {
        VERSION_1001 = 0x31303031,  // trackCloudAlpha in the file
        VERSION_1002 = 0x31303032,  // trackSkyHorizonColor / trackObjectColor / trackStarIntensity in the file
        VERSION_1003 = 0x31303033,  // trackTerrainColor2 in the file
    };

    // 0xA24CD0 (348 bytes): the strings empty, every track empty (the out-of-line track constructors
    // 0xA1BA30 / 0xA1BA90); the texts are left as they are.
    SEnvironmentRecord() {}
    // 0xA08D20 (865 bytes): the members' own (the track vectors, then the strings 0x84B0D0).

    // 0xA1B650 (977 bytes; a free __stdcall (ar, record, version) function in the original): writing,
    // the name, the two texts and the tracks; reading, the same for dwVersion (the default keys of the
    // tracks older versions lack). strGroup is not in the record's part of the file.
    void Serialize(CJArchiveFm& ar, DWORD dwVersion);

    LString             strName;        // +0x000
    char                achText1C[40];  // +0x01C length-prefixed in the file
    char                achText44[40];  // +0x044 length-prefixed in the file
    LString             strGroup;       // +0x06C the name of the group (environment.ifo's group table) that lists the record
    // The day tracks (time 0 .. 1) and the SWorld member UpdateEnvironment samples each into.
    SCameraVecTrack     trackSunColor;          // +0x088 m_vSunColor
    SCameraVecTrack     trackSkyTopColor;       // +0x0BC m_vSkyTopColor
    SCameraVecTrack     trackLightDiffuse;      // +0x0F0 m_vLightDiffuse
    SCameraVecTrack     trackLightAmbient;      // +0x124 m_vLightAmbient
    SCameraVecTrack     trackSunGlowColor;      // +0x158 m_vSunGlowColor
    SCameraVecTrack     trackTerrainColor;      // +0x18C m_vTerrainColor
    SCameraVecTrack     trackTerrainColor2;     // +0x1C0 m_vTerrainColor2; (0, 0, 0) at 0 and 1 before VERSION_1003
    SCameraVecTrack     trackSkyHorizonColor;   // +0x1F4 m_vSkyHorizonColor; (1, 1, 1) at 0 and 1 before VERSION_1002
    SCameraVecTrack     trackObjectColor;       // +0x228 m_vObjectColor; (1, 1, 1) at 0 and 1 before VERSION_1002
    SCameraScalarTrack  trackSunGlowSize;       // +0x25C m_fSunGlowSize ((v + 1) / 2)
    SCameraScalarTrack  trackSkyGradient;       // +0x288 m_fSkyGradient (1 - v, v clamped to -1 .. 1)
    SCameraVecTrack     trackFogColor;          // +0x2B4 m_vFogColor
    SCameraScalarTrack  trackFogStart;          // +0x2E8 m_fFogStart (v * the object view distance)
    SCameraScalarTrack  trackFogEnd;            // +0x314 m_fFogEnd (v * the object view distance)
    SCameraScalarTrack  trackCloudAlpha;        // +0x340 m_fCloudAlpha ((v + 1) / 2); 1 at 0 and 1 before VERSION_1001
    SCameraScalarTrack  trackStarIntensity;     // +0x36C m_fStarIntensity; 1 at 0 and 1 before VERSION_1002
};

C_ASSERT(offsetof(SEnvironmentRecord, strName)   == 0x000);
C_ASSERT(offsetof(SEnvironmentRecord, achText1C) == (sizeof(void*) == 8 ? 32 : 0x01C));
C_ASSERT(offsetof(SEnvironmentRecord, achText44) == (sizeof(void*) == 8 ? 72 : 0x044));
C_ASSERT(offsetof(SEnvironmentRecord, strGroup) == (sizeof(void*) == 8 ? 112 : 0x06C));
C_ASSERT(offsetof(SEnvironmentRecord, trackSunColor) == (sizeof(void*) == 8 ? 144 : 0x088));
C_ASSERT(offsetof(SEnvironmentRecord, trackSkyTopColor) == (sizeof(void*) == 8 ? 216 : 0x0BC));
C_ASSERT(offsetof(SEnvironmentRecord, trackLightDiffuse) == (sizeof(void*) == 8 ? 288 : 0x0F0));
C_ASSERT(offsetof(SEnvironmentRecord, trackLightAmbient) == (sizeof(void*) == 8 ? 360 : 0x124));
C_ASSERT(offsetof(SEnvironmentRecord, trackSunGlowColor) == (sizeof(void*) == 8 ? 432 : 0x158));
C_ASSERT(offsetof(SEnvironmentRecord, trackTerrainColor) == (sizeof(void*) == 8 ? 504 : 0x18C));
C_ASSERT(offsetof(SEnvironmentRecord, trackTerrainColor2) == (sizeof(void*) == 8 ? 576 : 0x1C0));
C_ASSERT(offsetof(SEnvironmentRecord, trackSkyHorizonColor) == (sizeof(void*) == 8 ? 648 : 0x1F4));
C_ASSERT(offsetof(SEnvironmentRecord, trackObjectColor) == (sizeof(void*) == 8 ? 720 : 0x228));
C_ASSERT(offsetof(SEnvironmentRecord, trackSunGlowSize) == (sizeof(void*) == 8 ? 792 : 0x25C));
C_ASSERT(offsetof(SEnvironmentRecord, trackSkyGradient) == (sizeof(void*) == 8 ? 856 : 0x288));
C_ASSERT(offsetof(SEnvironmentRecord, trackFogColor) == (sizeof(void*) == 8 ? 920 : 0x2B4));
C_ASSERT(offsetof(SEnvironmentRecord, trackFogStart) == (sizeof(void*) == 8 ? 992 : 0x2E8));
C_ASSERT(offsetof(SEnvironmentRecord, trackFogEnd) == (sizeof(void*) == 8 ? 1056 : 0x314));
C_ASSERT(offsetof(SEnvironmentRecord, trackCloudAlpha) == (sizeof(void*) == 8 ? 1120 : 0x340));
C_ASSERT(offsetof(SEnvironmentRecord, trackStarIntensity) == (sizeof(void*) == 8 ? 1184 : 0x36C));
C_ASSERT(sizeof(SEnvironmentRecord) == (sizeof(void*) == 8 ? 1248 : 0x398));
