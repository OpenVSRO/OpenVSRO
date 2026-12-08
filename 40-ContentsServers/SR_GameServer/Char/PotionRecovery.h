#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

class CGObjChar;

// PotionRecovery.cpp: the HP / MP a player gets back over time from potions (a member of
// CGObjPC: vf212 Init, vf214 Clear, vf415 Tick; sub_4EF450 Add). List 0 is HP, list 1 MP; an
// entry gives nAmount per tick for nTicks ticks.

struct POTION_RECOVERY
{
    int     nAmount;        // +0
    int     nTicks;         // +4

    // sub_49A0C0 (entry in esi): a fifth of the total (asserted positive) for 4 ticks,
    // clamped to 1 .. 1000000.
    explicit POTION_RECOVERY(int nTotal);
};
