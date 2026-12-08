#include "SIntLerp.h"

// 0x9D4E80
int SIntLerp::Update(float fElapsed)
{
    if (bDone)
        return 0;
    fT = fRate * fElapsed + fT;
    if (fT < 1.0f)
    {
        nValue = (int)(fT * (double)nRange + (double)nStart);
        return 1;
    }
    nValue = nEnd;
    fT     = 1.0f;
    bDone  = TRUE;
    return 1;
}
