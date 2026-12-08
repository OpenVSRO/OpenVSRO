#include "STimeCheck.h"
#include "SLocalClock.h"

namespace
{
    const DWORD MINUTES_PER_DAY     = 1440;
    const DWORD SECONDS_PER_MINUTE  = 60;
    const DWORD SECONDS_PER_HOUR    = 3600;
    const DWORD SECONDS_PER_DAY     = 86400;
    const DWORD HOURS_PER_DAY       = 24;
}

// 0x8B0070
STimeCheck::STimeCheck()
{
    dwStartTick = 0;
    dwLastTick = 0;
    dwInterval = 0;
    dwWrapCount = 0;
    n64BaseSeconds = 0;
}

// 0x8B00A0
BOOL STimeCheck::Start(DWORD dwNewInterval)
{
    DWORD dwTick = GetTickCount();
    dwInterval = dwNewInterval;
    dwStartTick = dwTick;
    dwLastTick = 0;
    if ( 1000 * dwNewInterval / MINUTES_PER_DAY == 0 )
        return FALSE;
    dwWrapCount = 0;
    dwFreeRunning = 1;
    return TRUE;
}

// 0x8B00F0
BOOL STimeCheck::InitTimer(DWORD dwNewInterval, DWORD dwDay, DWORD dwHour, DWORD dwMinute, DWORD dwSecond)
{
    DWORD dwTick = GetTickCount();
    dwInterval = dwNewInterval;
    dwStartTick = dwTick;
    dwLastTick = 0;
    if ( 1000 * dwNewInterval / MINUTES_PER_DAY == 0 )
        return FALSE;
    const int nSeconds = (int)(dwSecond + SECONDS_PER_MINUTE * (dwMinute + SECONDS_PER_MINUTE * (dwHour + HOURS_PER_DAY * dwDay)));
    n64BaseSeconds = nSeconds;
    dwWrapCount = 0;
    dwFreeRunning = 0;
    return TRUE;
}

// 0x8B0170
DWORD STimeCheck::UpdateTickCount()
{
    DWORD dwNow = GetTickCount();
    bool bWrapped = false;
    if ( dwStartTick == dwNow )
    {
        bWrapped = dwLastTick && dwLastTick < dwStartTick;
    }
    else if ( dwNow < dwStartTick && dwLastTick && dwLastTick >= dwStartTick )
    {
        dwNow += -1 - dwLastTick;
        bWrapped = true;
    }
    if ( bWrapped )
        ++dwWrapCount;
    dwLastTick = dwNow;
    return dwNow;
}

// 0x8B01B0
void STimeCheck::GetCurrentTime(SLocalClock* pClock)
{
    const DWORD dwNow = GetTickCount();
    const DWORD dwMsPerSecond = 1000 * dwInterval / MINUTES_PER_DAY;
    DWORD dwSeconds;
    if ( dwWrapCount )
    {
        const DWORD dwWrappedSeconds = dwWrapCount * (0xFFFFFFFF / dwMsPerSecond);
        if ( dwNow == dwStartTick && dwLastTick < dwStartTick )
            dwSeconds = dwWrappedSeconds;
        else
        {
            const DWORD dwElapsed = dwNow <= dwStartTick ? dwNow - dwLastTick - dwStartTick - 1 : dwNow - dwStartTick;
            dwSeconds = dwWrappedSeconds + dwElapsed / dwMsPerSecond;
        }
    }
    else
    {
        DWORD dwElapsed;
        if ( dwNow == dwStartTick && dwLastTick < dwStartTick )
            dwElapsed = 0xFFFFFFFF;
        else
            dwElapsed = dwNow < dwStartTick ? dwNow - dwLastTick - dwStartTick - 1 : dwNow - dwStartTick;
        dwSeconds = dwElapsed / dwMsPerSecond;
    }

    unsigned __int64 n64Seconds = dwSeconds;
    if ( !dwFreeRunning )
        n64Seconds += n64BaseSeconds;
    pClock->bySecond = (BYTE)(n64Seconds % SECONDS_PER_MINUTE);
    pClock->byMinute = (BYTE)(n64Seconds / SECONDS_PER_MINUTE % SECONDS_PER_MINUTE);
    pClock->byHour = (BYTE)(n64Seconds / SECONDS_PER_HOUR % HOURS_PER_DAY);
    pClock->wDay = (WORD)(n64Seconds / SECONDS_PER_DAY);
}
