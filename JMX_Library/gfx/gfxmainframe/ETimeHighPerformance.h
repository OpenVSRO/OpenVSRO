#pragma once

// ETimeHighPerformance.h: CETimeHighPerformance (RTTI .?AVCETimeHighPerformance@@ : CETime,
// vftable 0xE09440: Reset, Update), CETime on the performance counter: the elapsed time is
// measured in seconds as a double; no frame limit, speed or smoothing. Obj ETime.cpp. Its
// constructor 0xBA9D00 is no IDA function and has no direct caller in the client (the class may be
// unused). Method and member names ours.

#include "gfx/gfxmainframe/ETime.h"

// CETimeHighPerformance, size 0x78.
class CETimeHighPerformance : public CETime
{
public:
    // 0xBA9D00: CETime, m_dLastCount 0.0, then Reset (direct call).
    CETimeHighPerformance();

    // 0xBA9B10: totals cleared, both counter marks set to the counter now (m_dwTime and the float
    // total are kept).
    virtual void Reset();                                                       // 0
    // 0xBA9B30: the counter step in seconds (0 when negative); frames per second counted per
    // counter-frequency step; the milliseconds are (int)(seconds as float * 1000.0). TRUE.
    virtual BOOL Update();                                                      // 1

public:
    double  m_dLastCount;       // +68 counter at the last Update
    double  m_dSecondCount;     // +70 counter at the last frames-per-second sample
};

C_ASSERT(FIELD_OFFSET(CETimeHighPerformance, m_dLastCount) == (sizeof(void*) == 8 ? 112 : 0x68));
C_ASSERT(sizeof(CETimeHighPerformance) == (sizeof(void*) == 8 ? 128 : 0x78));
