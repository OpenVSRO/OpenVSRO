#include "BSLib/PoolSpinLock.h"

#include <windows.h>

unsigned CPoolSpinLock::s_nSpinMax = 30;
unsigned CPoolSpinLock::s_nLastSpins = 0;

namespace
{
    enum
    {
        SPIN_HIGH_MAX   = 1000,
        SPIN_LOW_MAX    = 30
    };
}

void CPoolSpinLock::Acquire()
{
    volatile LONG* pLock = reinterpret_cast<volatile LONG*>(&m_lLock);
    if (InterlockedExchange(pLock, 1) == 0)
    {
        return;
    }

    unsigned nSpinMax = s_nSpinMax;
    unsigned nLastSpins = s_nLastSpins;
    volatile unsigned nJunk = 17;
    for (unsigned i = 0; i < nSpinMax; ++i)
    {
        if (i < nLastSpins / 2 || *pLock != 0)
        {
            // Burns a little time without touching the lock.
            nJunk *= nJunk;
            nJunk *= nJunk;
            nJunk *= nJunk;
            nJunk *= nJunk;
            continue;
        }
        if (InterlockedExchange(pLock, 1) == 0)
        {
            // Spinning worked: spin longer next time.
            s_nLastSpins = i;
            s_nSpinMax = SPIN_HIGH_MAX;
            return;
        }
    }

    // Probably scheduled against the holder: sleep with a growing delay.
    s_nSpinMax = SPIN_LOW_MAX;
    for (int i = 0; ; ++i)
    {
        int nLogNsec = i + 6;
        if (nLogNsec > 27)
        {
            nLogNsec = 27;
        }
        if (InterlockedExchange(pLock, 1) == 0)
        {
            return;
        }
        if (nLogNsec <= 20)
        {
            Sleep(0);
        }
        else
        {
            Sleep(1 << (nLogNsec - 20));
        }
    }
}
