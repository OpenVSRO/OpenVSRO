#pragma once

// TimeSleep.h: CTimeSleep (RTTI .?AVCTimeSleep@@, vftable 0xE0942C: the scalar deleting
// destructor only), a scope guard that pads a block to a minimum duration: the destructor sleeps
// for the rest of the period. Obj ETime.cpp. The constructor 0xBA9BD0 is no IDA function (callers
// inline it or call it unanalysed). Member names ours.

#include <windows.h>

// CTimeSleep, size 0x10.
class CTimeSleep
{
public:
    // 0xBA9BD0
    CTimeSleep(DWORD dwPeriod);
    // 0xBA9C00 (scalar deleting dtor 0xBA9C30): sleeps until dwPeriod ms have passed since the
    // constructor (nothing when the clock wrapped or the period is over).
    virtual ~CTimeSleep();                                                      // 0

public:
    bool    m_bActive;      // +04 true from the constructor until the destructor
    DWORD   m_dwPeriod;     // +08
    DWORD   m_dwStartTime;  // +0C timeGetTime at construction
};

C_ASSERT(sizeof(CTimeSleep) == (sizeof(void*) == 8 ? 24 : 0x10));
