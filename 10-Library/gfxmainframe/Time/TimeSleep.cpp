#include "TimeSleep.h"

#include <mmsystem.h>               // timeGetTime

// 0xBA9BD0
CTimeSleep::CTimeSleep(DWORD dwPeriod)
{
    m_bActive = true;
    m_dwPeriod = dwPeriod;
    m_dwStartTime = timeGetTime();
}

// 0xBA9C00 (unsigned compares: jb / jnb)
CTimeSleep::~CTimeSleep()
{
    DWORD dwNow = timeGetTime();
    if (dwNow >= m_dwStartTime)
    {
        DWORD dwPassed = dwNow - m_dwStartTime;
        if (dwPassed < m_dwPeriod)
            Sleep(m_dwPeriod - dwPassed);
    }
    m_bActive = false;
}
