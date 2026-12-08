#pragma once

// SMapObjectFade: the distance fade of a map object (no RTTI, the name is ours): SIsBig +0x1E and
// SMapDungeon +0x1E. 13 bytes, packed like SWorld: the fade state, the object's radius, the fade alpha
// (0 .. 255) and the SWorld::m_nTextureLodGeneration the object was last seen in. The methods are
// __thiscall on the sub-object (this = object + 0x1E): SetRadiusFromBounds 0xA389F0 (the resource
// loaders), UpdateRadiusAdjustedFade 0xA38A50 / UpdateDistanceFade 0xA38BC0 (SWorld::UpdateWorld, F3).

#include <windows.h>

#pragma pack(push, 1)

struct SMapObjectFade
{
    enum
    {
        STATE_HIDDEN    = 0,
        STATE_FADE_IN   = 1,
        STATE_VISIBLE   = 2,
        STATE_FADE_OUT  = 3,
    };

    // 0xA389F0: fRadius = half the xz diagonal of the bounds (min.xyz, max.xyz).
    void SetRadiusFromBounds(const float* pfBounds);
    // 0xA38A50: Update with the distance less the object's radius.
    BOOL UpdateRadiusAdjustedFade(float fDistance, float fRange);
    // 0xA38BC0: one frame of the fade of an object fDistance away (fRange: the fade distance). An object
    // out of range that was not seen in the last 50 generations is hidden at once. TRUE while the object
    // is drawn (visible or fading).
    BOOL UpdateDistanceFade(float fDistance, float fRange);

    BYTE    byState;        // +0x00 STATE_*
    float   fRadius;        // +0x01
    float   fAlpha;         // +0x05 0 .. 255
    DWORD   dwGeneration;   // +0x09 SWorld::m_nTextureLodGeneration when last seen (SWorld::ShiftBlock)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SMapObjectFade, fRadius)      == 0x01);
C_ASSERT(FIELD_OFFSET(SMapObjectFade, fAlpha)       == 0x05);
C_ASSERT(FIELD_OFFSET(SMapObjectFade, dwGeneration) == 0x09);
C_ASSERT(sizeof(SMapObjectFade) == 13);
