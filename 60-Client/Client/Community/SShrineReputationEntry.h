#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SShrineReputationEntry: the reputation state of one Egypt shrine, a value of
// CGlobalDataManager::m_map764 (keyed 0 / 1, the values freed with free; read by
// CNIFConfirmReputation::RefreshReputation 0x5901F0). Allocated with 0x14 bytes by CGlobalDataManager::SetShrineSchedule / SetShrineUnionKind.
struct SShrineReputationEntry
{
    BYTE  byUnionKind;          // +0x00 0 none, 1 merchants / hunters, 2 thieves, 3 all
    BYTE  abyEntranceTime[4];   // +0x01 the four numbers of "UIIT_STT_SCHEDULE"
    BYTE  abyPeriodStart[4];    // +0x05
    BYTE  abyReserved09[3];
    DWORD dwReputationA;        // +0x0C the gauge's left value
    DWORD dwReputationB;        // +0x10 the gauge's right value
};
C_ASSERT(offsetof(SShrineReputationEntry, abyPeriodStart) == 0x05);
C_ASSERT(offsetof(SShrineReputationEntry, dwReputationA)  == 0x0C);
C_ASSERT(offsetof(SShrineReputationEntry, dwReputationB)  == 0x10);
C_ASSERT(sizeof(SShrineReputationEntry) == 0x14);
