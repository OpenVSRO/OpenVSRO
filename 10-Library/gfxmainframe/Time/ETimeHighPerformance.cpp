#include "ETimeHighPerformance.h"

// 0xBA99E0 (only caller Update): the counter frequency as a double (high part * 2^32 + low part
// unsigned). Name ours.
double GetPerformanceFrequency()
{
    LARGE_INTEGER Frequency;
    QueryPerformanceFrequency(&Frequency);
    return (double)Frequency.HighPart * 4294967296.0 + (double)Frequency.LowPart;
}

// 0xBA9A10 (callers Reset, Update): the counter as a double. Name ours.
double GetPerformanceCounter()
{
    LARGE_INTEGER PerformanceCount;
    QueryPerformanceCounter(&PerformanceCount);
    return (double)PerformanceCount.HighPart * 4294967296.0 + (double)PerformanceCount.LowPart;
}

// 0xBA9D00
CETimeHighPerformance::CETimeHighPerformance()
{
    m_dLastCount = 0.0;
    CETimeHighPerformance::Reset();
}

// 0xBA9B10
void CETimeHighPerformance::Reset()
{
    m_dwTotalTime = 0;
    m_nTotalFrames = 0;
    double dCount = GetPerformanceCounter();
    m_dLastCount = dCount;
    m_dSecondCount = dCount;
}

// 0xBA9B30. x87: the step is (now - last) / frequency, clamped below at 0.0 (fcom with fldz);
// "now - second mark > frequency" (fcomp, jp) starts a new frames-per-second sample, else the
// frame is counted.
BOOL CETimeHighPerformance::Update()
{
    double dNow = GetPerformanceCounter();
    double dFrequency = GetPerformanceFrequency();
    double dElapsed = (dNow - m_dLastCount) / dFrequency;
    if (dElapsed < 0.0)
        dElapsed = 0.0;
    m_dLastCount = dNow;
    if (dNow - m_dSecondCount > dFrequency)
    {
        m_dSecondCount = dNow;
        m_nFps = m_nFrameCount;
        m_nFrameCount = 0;
    }
    else
    {
        ++m_nFrameCount;
    }

    ++m_nTotalFrames;
    float fElapsed = (float)dElapsed;
    m_fElapsedTime = fElapsed;
    m_fTotalTime += fElapsed;
    int nElapsed = (int)(fElapsed * 1000.0);
    m_dwTotalTime += nElapsed;
    m_dwTime += nElapsed;
    m_nElapsedTime = nElapsed;
    return TRUE;
}
