#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// One timer of a CObjChild timer table (CObjChild::m_timers, an LList<STimerEntry>). The list node
// is 8 bytes of next/prev links followed by this 0x14-byte value, so one node is 0x1C bytes (the
// sentinel size the original allocates and frees). Built by CObjChild::AddTimer (0xB93320) as
// {id, interval, g_dwFrameTime, 0, TIMER_ALIVE|TIMER_ENABLED}; fired by CObjChild::UpdateTimers
// (0xB933D0) and purged there once its flags drop to 0 (CObjChild::KillTimer / ClearAllTimers).
struct STimerEntry
{
    enum
    {
        TIMER_ALIVE   = 0x01,   // cleared (with the whole byte) by KillTimer/ClearAllTimers -> purged
        TIMER_ENABLED = 0x02,   // EnableTimer sets, DisableTimer clears; fires only with both bits
    };

    DWORD dwTimerId;        // +0x00  caller-chosen key (0 = none / killed)
    DWORD dwIntervalMs;     // +0x04  minimum ms between two fires (AddTimer turns 0 into 1)
    DWORD dwLastFireTime;   // +0x08  g_dwFrameTime of the last fire (or of AddTimer)
    DWORD dwFireCount;      // +0x0C  number of fires so far
    BYTE  byFlags;          // +0x10  TIMER_* bits
    BYTE  abPad11[3];       // +0x11  padding to the 0x14 value size
};

C_ASSERT(sizeof(STimerEntry) == 0x14);
C_ASSERT(offsetof(STimerEntry, dwTimerId)      == 0x00);
C_ASSERT(offsetof(STimerEntry, dwIntervalMs)   == 0x04);
C_ASSERT(offsetof(STimerEntry, dwLastFireTime) == 0x08);
C_ASSERT(offsetof(STimerEntry, dwFireCount)    == 0x0C);
C_ASSERT(offsetof(STimerEntry, byFlags)        == 0x10);
