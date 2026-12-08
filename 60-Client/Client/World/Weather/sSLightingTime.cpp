#include "sSLightingTime.h"
#include <string.h>   // memset

namespace
{
    const BYTE kOpaque = 0xFF;
    // sFadeBase::GetPhase
    enum { PHASE_FADE_IN = 0, PHASE_HOLD = 1, PHASE_FADE_OUT = 2 };
}

// 0x507210
sSLightingTime::sSLightingTime()
{
    ResetTimings();
}

// 0x504860
int sSLightingTime::ResetTimings()
{
    const int nResult = sFadeBase::ResetTimings();
    dwDurationMs = 0;
    byAlpha = 0;
    byRed = 0;
    byGreen = 0;
    byBlue = 0;
    byMode = 0;
    memset(aVertices, 0, sizeof(aVertices));
    return nResult;
}

// 0x504890
int sSLightingTime::Update(int nDeltaMs)
{
    m_currentTime += nDeltaMs;
    switch ( GetPhase() )
    {
    case PHASE_FADE_IN:
        byAlpha = (BYTE)GetFadeInAlpha();
        return 1;
    case PHASE_HOLD:
        byAlpha = kOpaque;
        return 1;
    case PHASE_FADE_OUT:
        byAlpha = (BYTE)GetFadeOutAlpha();
        return 1;
    default:
        OnFinished();
        return 0;
    }
}
