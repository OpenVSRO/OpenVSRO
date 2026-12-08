#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SLocalClock: the local game clock's reading STimeCheck::GetCurrentTime (0x8B01B0) fills (no RTTI;
// name ours). Its callers clear the day, hour and minute only; CPSMission::UpdateWorldTimeOfDay reads
// the second at +4 as well.
struct SLocalClock
{
    WORD wDay;        // +0x00 the moon phase of the world
    BYTE byHour;      // +0x02
    BYTE byMinute;    // +0x03
    BYTE bySecond;    // +0x04
};

C_ASSERT(offsetof(SLocalClock, byMinute) == 0x03);
C_ASSERT(offsetof(SLocalClock, bySecond) == 0x04);
