#include "SimpleTimer.h"

#include <mmsystem.h>               // timeGetTime
#include <numeric>                  // std::accumulate

// 0x62BE20
CSimpleTimer::CSimpleTimer()
{
    m_dwWindow = 2000;
    m_dwMaxCarry = 200;
    Reset();
}

// 0x62BD70
CSimpleTimer::~CSimpleTimer()
{
}

// 0x62BD40
void CSimpleTimer::Reset()
{
    m_dwStep = 0;
    m_dwCarry = 0;
    m_dwTotalTime = 0;
    m_listStep.clear();
    m_dwLastTime = m_dwTime = timeGetTime();
}

// 0x62BEC0. The sum walks the list without iterator checks (std::accumulate over unchecked
// iterators); all arithmetic unsigned (div, jb / ja).
void CSimpleTimer::Update()
{
    DWORD dwNow = timeGetTime();
    DWORD dwPrevTime = m_dwLastTime;
    m_dwLastTime = dwNow;
    DWORD dwStep = dwNow - dwPrevTime;
    m_listStep.push_back(dwStep);

    DWORD dwSum = std::accumulate(m_listStep.begin(), m_listStep.end(), (DWORD)0);
    DWORD dwAverage = dwSum / (DWORD)m_listStep.size();
    while (dwSum >= m_dwWindow)
    {
        dwSum -= m_listStep.front();
        m_listStep.pop_front();
    }

    m_dwCarry += dwStep;
    if (m_dwCarry <= dwAverage || m_dwWindow <= m_dwCarry)
    {
        DWORD dwCarry = m_dwCarry;
        m_dwTotalTime += dwCarry;
        m_dwStep = dwCarry;
        m_dwCarry = 0;
        m_dwTime = dwPrevTime + dwCarry;
        if (m_dwWindow == 0)
            m_listStep.clear();
    }
    else
    {
        m_dwStep = dwAverage + (m_dwCarry - dwAverage) / 20;
        m_dwCarry -= m_dwStep;
        if (m_dwCarry > m_dwMaxCarry)
        {
            m_dwStep += m_dwCarry - m_dwMaxCarry;
            m_dwCarry = m_dwMaxCarry;
        }
        m_dwTotalTime += m_dwStep;
        m_dwTime = dwPrevTime + m_dwStep;
    }
}
