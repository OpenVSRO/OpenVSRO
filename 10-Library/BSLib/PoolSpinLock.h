#pragma once

// Spin lock of the pooled node allocator (BSLib/PoolAlloc.h): one lock word, taken with
// InterlockedExchange; a busy lock is spun on for a while, then waited for with a growing
// Sleep. The spin tuning (s_nSpinMax / s_nLastSpins) is shared by every lock of this kind.
// It is the SGI STL _STL_mutex_lock / _STL_mutex_spin of the Win32 build.
// No vftable and no constructor: the lock lives in zero-initialised static storage.
struct CPoolSpinLock
{
    // launcher 0x406430, sro_client 0x4105C0 (a __thiscall on the lock word)
    void Acquire();

    void Release()
    {
        m_lLock = 0;
    }

    volatile long m_lLock;          // launcher 0x50d044, sro_client 0x115E9B4

    static unsigned s_nSpinMax;     // launcher 0x4b6f6c, sro_client 0xEE32D0 (30)
    static unsigned s_nLastSpins;   // launcher 0x50cfe8, sro_client 0x115E95C
};
