#pragma once

// ReuseDelay.h: SReuseDelay, one reuse delay (cool down) of CItemReuseDelayManager
// (ItemReuseDelayManager.h). No RTTI; struct and member names ours, from the users: the
// manager's list holds one per delay kind, its two maps one per group / item ID. Built on the
// stack by the Add* members (aggregate stores, no constructor body).

#include <windows.h>

// Delay kinds the manager itself tests (the callers pass more: 1..17, 29 = 3,600,000 ms and 30 =
// 1,200,000 ms from the packet handler 0x88DAD0 ...). Names ours.
enum
{
    REUSE_DELAY_KIND_PERSISTENT = 16,   // does not expire: Update holds it at 1 ms until
                                        // RemovePersistentDelays (CGWnd 0x787860)
    REUSE_DELAY_KIND_ITEM       = 18,   // group / item delays (0x778960 sends kind 18 to the maps)
};

// SReuseDelay (0x14)
struct SReuseDelay
{
    DWORD   dwKind;         // +00 REUSE_DELAY_KIND_*, or the caller's kind for the list
    DWORD   dwGroup;        // +04 the group of a group delay, else 0
    int     nTotalTime;     // +08 ms
    int     nRemainTime;    // +0C ms, counted down by CItemReuseDelayManager::Update
    float   fRemainRate;    // +10 nRemainTime / nTotalTime (not below 0), set by Update
};

C_ASSERT(sizeof(SReuseDelay) == 0x14);
