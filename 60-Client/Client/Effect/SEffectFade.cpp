#include "SEffectFade.h"

namespace
{
    const float kMinFadeSeconds = 0.001f;
}

// 0xA48070
void SEffectFade::Init(WORD wStartAlpha, float fSeconds)
{
    if (fSeconds >= kMinFadeSeconds)
    {
        fDuration    = fSeconds;
        fInvDuration = 1.0f / fSeconds;
    }
    else
    {
        fDuration    = 0.0f;
        fInvDuration = 1.0f;
    }
    fProgress = 1.0f;
    wAlpha    = wStartAlpha;
    wTo       = wStartAlpha;
    wFrom     = wStartAlpha;
    nRange    = 0;
    bDone     = 1;
}

// 0xA47D20
int SEffectFade::Update(float fElapsed)
{
    if (bDone)
        return 0;

    fProgress = fInvDuration * fElapsed + fProgress;
    if (fProgress < 1.0f)
    {
        wAlpha = (WORD)(int)(fProgress * (double)nRange + (double)wFrom);
        return 1;
    }
    wAlpha    = wTo;
    fProgress = 1.0f;
    bDone     = 1;
    return 1;
}
