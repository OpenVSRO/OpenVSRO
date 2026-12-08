#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SOwnedTimerData: the block CGInterface keeps in its owned-data map (RegisterOwnedData 0x789380,
// key = the state key) for a special state of kind 12, a server event mission reward: written by
// CNetProcessThird::OnServerEventMission (0x89DBF0, operator new 0x18, freed with free), read by
// CIFMagicStateBoard. No RTTI; names ours.
struct SOwnedTimerData
{
    DWORD dwMissionId;          // +0x00 the text key SN_SERVER_EVENT_MISSION_<id>
    DWORD dwStateKey;           // +0x04 the owned-data / special-state key
    DWORD dwRewardType;         // +0x08 1: the experience rewards below
    DWORD dwDurationSeconds;    // +0x0C
    DWORD dwRemainingSeconds;   // +0x10
    BYTE  byJobExpPercent;      // +0x14
    BYTE  bySkillExpPercent;    // +0x15
    BYTE  abyPad16[2];          // +0x16
};
C_ASSERT(offsetof(SOwnedTimerData, dwRemainingSeconds) == 0x10);
C_ASSERT(offsetof(SOwnedTimerData, bySkillExpPercent)  == 0x15);
C_ASSERT(sizeof(SOwnedTimerData) == 0x18);
