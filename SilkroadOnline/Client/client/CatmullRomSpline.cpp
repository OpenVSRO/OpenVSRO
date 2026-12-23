#include "CatmullRomSpline.h"

namespace
{
    // One component: 0.5 * (2 p1 + (p2 - p0) t + (2 p0 - 5 p1 + 4 p2 - p3) t^2
    //                      + (3 p1 - p0 - 3 p2 + p3) t^3).
    float CatmullRom(float t, float fP0, float fP1, float fP2, float fP3)
    {
        const float fT2 = t * t;
        const float fT3 = fT2 * t;
        return 0.5f * (2.0f * fP1 + (fP2 - fP0) * t
                       + (fP0 * 2.0f - fP1 * 5.0f + fP2 * 4.0f - fP3) * fT2
                       + (fP1 * 3.0f - fP0 - 3.0f * fP2 + fP3) * fT3);
    }

    // 2pi and pi as the floats the original compares and adds with.
    const double kTwoPi = 6.2831854820251465;
    const double kPi    = 3.1415927410125732;

    // Moves *pAngle by whole turns until it lies on the near side of *pPrevious: when the difference
    // is further than half a turn the angle is lowered to (or raised to) the previous one.
    void UnwrapAgainst(const float* pPrevious, float* pAngle)
    {
        float fDelta = *pAngle - *pPrevious;
        bool bLower = (fDelta < 0.0) ? (fDelta > -kPi) : (fDelta > kPi);
        if ( bLower )
        {
            while ( *pPrevious < *pAngle )
                *pAngle = (float)(*pAngle - kTwoPi);
        }
        else
        {
            while ( *pPrevious > *pAngle )
                *pAngle = (float)(*pAngle + kTwoPi);
        }
    }
}

// 0x4DEEE0
void UnwrapAngleSequence4(float* p0, float* p1, float* p2, float* p3)
{
    UnwrapAgainst(p0, p1);
    UnwrapAgainst(p1, p2);
    UnwrapAgainst(p2, p3);
}

// 0x4E0920
float* CatmullRomVec3(void* /*pTrack*/, float t, float* pOut,
                      float* p0, float* p1, float* p2, float* p3)
{
    pOut[0] = CatmullRom(t, p0[0], p1[0], p2[0], p3[0]);
    pOut[1] = CatmullRom(t, p0[1], p1[1], p2[1], p3[1]);
    pOut[2] = CatmullRom(t, p0[2], p1[2], p2[2], p3[2]);
    return pOut;
}

// 0x4DF7D0
float* CatmullRomScalar(void* /*pTrack*/, float t, float* pOut,
                        float* p0, float* p1, float* p2, float* p3)
{
    pOut[0] = CatmullRom(t, p0[0], p1[0], p2[0], p3[0]);
    return pOut;
}
