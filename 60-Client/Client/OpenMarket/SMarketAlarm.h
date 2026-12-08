#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <time.h>             // __time32_t

// SMarketAlarm: one line of the open market alarm window (CNIFOpenMarketAlramWnd; no RTTI, name ours):
// the summary of a market entry (SMarketEntry) the window collects from the registration page (on
// sale / expired) and the settlement page (sold). sizeof 0x10 (the section vectors step by 16 bytes).
struct SMarketAlarm
{
    DWORD       dwId;           // +0x00 SMarketEntry::dwId
    DWORD       dwRefItemId;    // +0x04 SMarketEntry::dwRefItemId (the item name)
    BYTE        byState;        // +0x08 SMarketEntry::byState (0 on sale, 1 sold, 2 expired)
    BYTE        abyPad09[3];
    __time32_t  tExpire;        // +0x0C SMarketEntry::tExpire (the minutes left)
};

C_ASSERT(offsetof(SMarketAlarm, dwRefItemId) == 0x04);
C_ASSERT(offsetof(SMarketAlarm, byState)     == 0x08);
C_ASSERT(offsetof(SMarketAlarm, tExpire)     == 0x0C);
C_ASSERT(sizeof(SMarketAlarm) == 0x10);
