#include "SMapObjectFade.h"
#include <math.h>                               // sqrt
#include "Landscape/MapEngine/SWorld.h"         // g_World: the generation counter
#include "gfxmainframe/Time/FrameTime.h"         // g_fElapsedTime

namespace
{
    const float kFadeAlphaMax      = 255.0f;
    const float kFadeAlphaPerSecond = 512.0f;
    // An object out of range that was not seen in this many generations is hidden without a fade.
    const DWORD kFadeKeepGenerations = 50;
}

// 0xA389F0
void SMapObjectFade::SetRadiusFromBounds(const float* pfBounds)
{
    float fHalfX = (pfBounds[3] - pfBounds[0]) * 0.5f;
    float fHalfZ = 0.5f * (pfBounds[5] - pfBounds[2]);
    fRadius = (float)sqrt(fHalfZ * fHalfZ + fHalfX * fHalfX);
}

// 0xA38A50
BOOL SMapObjectFade::UpdateRadiusAdjustedFade(float fDistance, float fRange)
{
    return UpdateDistanceFade(fDistance - fRadius, fRange);
}

// 0xA38BC0 (also the body of 0xA38A50, which the original repeats). The return values are the
// original's: an object in range that is visible, or that was fading out (now fading in again), gives
// FALSE; a stale object out of range gives TRUE.
BOOL SMapObjectFade::UpdateDistanceFade(float fDistance, float fRange)
{
    if ( fRange <= fDistance )
    {
        // Out of range: fade out.
        if ( dwGeneration + kFadeKeepGenerations < g_World.m_nTextureLodGeneration )
        {
            byState = STATE_HIDDEN;
            fAlpha = 0.0f;
            return TRUE;
        }
        switch ( byState )
        {
        case STATE_HIDDEN:
            fAlpha = 0.0f;
            return FALSE;
        case STATE_FADE_IN:
            byState = STATE_FADE_OUT;
            return TRUE;
        case STATE_VISIBLE:
            byState = STATE_FADE_OUT;
            fAlpha = kFadeAlphaMax;
            return TRUE;
        case STATE_FADE_OUT:
            fAlpha = fAlpha - g_fElapsedTime * kFadeAlphaPerSecond;
            if ( fAlpha <= 0.0f )
            {
                fAlpha = 0.0f;
                byState = STATE_HIDDEN;
            }
            return TRUE;
        }
        return FALSE;
    }

    // In range: fade in (at once when well inside the range).
    switch ( byState )
    {
    case STATE_HIDDEN:
        if ( fDistance * 1.5f <= fRange )
        {
            byState = STATE_VISIBLE;
            fAlpha = kFadeAlphaMax;
        }
        else
        {
            byState = STATE_FADE_IN;
            fAlpha = 0.0f;
        }
        return TRUE;
    case STATE_FADE_IN:
        fAlpha = g_fElapsedTime * kFadeAlphaPerSecond + fAlpha;
        if ( fAlpha >= kFadeAlphaMax )
        {
            byState = STATE_VISIBLE;
            fAlpha = kFadeAlphaMax;
        }
        return TRUE;
    case STATE_FADE_OUT:
        byState = STATE_FADE_IN;
        return FALSE;
    }
    return FALSE;
}
