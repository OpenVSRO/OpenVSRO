#include "ETime.h"

#include <mmsystem.h>               // timeGetTime

// 0xBA9CC0. Reset is called directly (the static type in a constructor).
CETime::CETime()
{
    m_fSpeed = 1.0f;
    m_dwFpsTime = 0;
    m_nFrameCount = 0;
    m_nFps = 0;
    m_nFrameRate = 0;
    m_dwFrameInterval = 0;
    m_dwUnused = 0;
    m_nElapsedTime = 0;
    m_dwTotalTime = 0;
    m_bSmoothing = FALSE;
    CETime::Reset();
}

// 0xBA9AD0
void CETime::Reset()
{
    m_fTotalTime = 0.0f;
    m_dwTotalTime = 0;
    m_nTotalFrames = 0;
    m_dwTime = timeGetTime();
}

// 0xBA9E70. The interval test and the division are unsigned (jnb, div); the skip limit is a
// signed compare (jle). x87: fild of the clock step, fmul by the float speed, __ftol2; the seconds
// are the int milliseconds / 1000.0 rounded to float.
BOOL CETime::Update()
{
    DWORD dwNow = timeGetTime();
    DWORD dwPrev = m_dwTime;
    if (m_dwFrameInterval)
    {
        if (dwNow - dwPrev < m_dwFrameInterval)
            return FALSE;
        if (dwNow > dwPrev)
        {
            int nFrames = (dwNow - dwPrev) / m_dwFrameInterval;
            m_nSkippedFrames = nFrames;
            m_dwTime = dwPrev + m_dwFrameInterval * nFrames;
            if (nFrames > 20)
                m_nSkippedFrames = 20;
        }
        else
        {
            m_nSkippedFrames = 1;
            m_dwTime = dwNow;
        }
    }
    else
    {
        m_dwTime = dwNow;
    }

    int nFrames = ++m_nFrameCount;
    if (dwNow - m_dwFpsTime > 1000)
    {
        m_dwFpsTime = dwNow;
        m_nFps = nFrames;
        m_nFrameCount = 0;
    }

    ++m_nTotalFrames;
    m_nElapsedTime = (int)((int)(m_dwTime - dwPrev) * m_fSpeed);
    if (m_bSmoothing)
        m_nElapsedTime = (int)m_Smoother.Smooth(m_nElapsedTime);

    m_dwTotalTime += m_nElapsedTime;
    float fElapsed = (float)(m_nElapsedTime / 1000.0);
    m_fElapsedTime = fElapsed;
    m_fTotalTime += fElapsed;
    return TRUE;
}

// 0xBA9AA0
void CETime::SetFrameRate(UINT nFrameRate)
{
    m_nFrameRate = nFrameRate;
    if (nFrameRate)
        m_dwFrameInterval = 1000 / nFrameRate;
    else
        m_dwFrameInterval = 0;
}

// 0xBA9B00
void CETime::DisableSmoothing()
{
    m_bSmoothing = FALSE;
}

// 0xBA9C80
void CETime::EnableSmoothing(DWORD dwWindow, DWORD dwMaxCarry)
{
    m_bSmoothing = TRUE;
    m_Smoother.Init(dwWindow, dwMaxCarry);
}
