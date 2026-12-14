#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SArenaRankEntry: one line of the battle arena ranking (CNIFBattleArenaRankWnd keeps five).
// Constructor 0x582DC0 (all zero, empty name), destructor 0x582DE0. 0x24 bytes.
struct SArenaRankEntry
{
    // 0x582DC0
    SArenaRankEntry() : byTeam(0), dwPoints(0) {}

    BYTE     byTeam;            // +0x00 1 the red dragon team, otherwise the blue tiger team
    BYTE     abyReserved01[3];
    DWORD    dwPoints;          // +0x04 0: the line (and the following ones) are not shown
    LWString strName;           // +0x08
};
C_ASSERT(sizeof(SArenaRankEntry) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SArenaRankEntry, dwPoints) == 0x04);
C_ASSERT(offsetof(SArenaRankEntry, strName)  == 0x08);
