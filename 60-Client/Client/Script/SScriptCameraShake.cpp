#include "SScriptCameraShake.h"
#include <stdlib.h>   // rand

namespace
{
    const double kOffsetScale = 100.0;   // the amplitude is in hundredths of a world unit

    // A random offset within +- dwAmplitude hundredths (unsigned modulo, as the original).
    float RandomOffset(DWORD dwAmplitude)
    {
        const DWORD dwValue = (DWORD)rand() % (2 * dwAmplitude);
        return (float)((double)(int)(dwValue - dwAmplitude) / kOffsetScale);
    }
}

// 0x504A00
void SScriptCameraShake::Update(DWORD dwDeltaMs)
{
    const float fShare = (float)((double)dwDeltaMs / (double)dwDurationMs);
    const DWORD dwAmplitude = (DWORD)nAmplitude;
    const int nDecay = (int)(__int64)(fShare * (double)dwAmplitude);
    nAmplitude = (int)(dwAmplitude - nDecay);
    if ( dwAmplitude == (DWORD)nDecay )
        nAmplitude = 1;

    switch ( nAxis )
    {
    case 0:
        {
            const float fOffsetXNew = RandomOffset((DWORD)nAmplitude);
            const float fOffsetYNew = RandomOffset((DWORD)nAmplitude);
            fOffsetX = fOffsetXNew;
            fOffsetY = fOffsetYNew;
        }
        break;
    case 1:
        fOffsetY = RandomOffset((DWORD)nAmplitude);
        break;
    case 2:
        fOffsetX = RandomOffset((DWORD)nAmplitude);
        break;
    }
}
