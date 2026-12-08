#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// <winbase.h> keeps the 16-bit GetCurrentTime() as a macro for GetTickCount(); it would rename the
// member below.
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

struct SLocalClock;

// STimeCheck: the local game clock of the client settings (SClientSettings+0xF8; CGame's start-up
// starts it with 30, the server's local time (CNetProcessIn) sets it with InitTimer). No RTTI; name
// ours. Packed to 4 like the original (the 64-bit base time sits at +0x10). dwInterval is the real minutes of one game day, so one game second lasts
// 1000 * dwInterval / 1440 ms; the GetTickCount wrap-arounds are counted. 0x1C bytes.
#pragma pack(push, 4)
struct STimeCheck
{
    // 0x8B0070: the first six dwords cleared (dwFreeRunning is left alone; the owner is static storage).
    STimeCheck();
    // 0x8B00A0: remember dwInterval and the current tick, clear the last tick; FALSE when a game second
    // would last 0 ms, else the clock runs from 0 (no base time).
    BOOL Start(DWORD dwInterval);
    // 0x8B00F0 (index InitTimer): Start with the base time dwDay / dwHour / dwMinute / dwSecond.
    BOOL InitTimer(DWORD dwInterval, DWORD dwDay, DWORD dwHour, DWORD dwMinute, DWORD dwSecond);
    // 0x8B0170 (index UpdateTickCount): count a GetTickCount wrap-around since the last call; the
    // value stored as the last tick (after a wrap: the original's now - last - 1).
    DWORD UpdateTickCount();
    // 0x8B01B0 (index GetCurrentTime): the game day, hour, minute and second now.
    void GetCurrentTime(SLocalClock* pClock);

    DWORD   dwInterval;       // +0x00 real minutes per game day
    DWORD   dwStartTick;      // +0x04 GetTickCount at Start / InitTimer
    DWORD   dwLastTick;       // +0x08 UpdateTickCount's last value
    DWORD   dwWrapCount;      // +0x0C GetTickCount wrap-arounds since the start
    __int64 n64BaseSeconds;   // +0x10 the game time at InitTimer
    DWORD   dwFreeRunning;    // +0x18 1 after Start (no base time), 0 after InitTimer
};
#pragma pack(pop)
C_ASSERT(sizeof(STimeCheck) == 0x1C);
C_ASSERT(offsetof(STimeCheck, n64BaseSeconds) == 0x10);
C_ASSERT(offsetof(STimeCheck, dwFreeRunning) == 0x18);
