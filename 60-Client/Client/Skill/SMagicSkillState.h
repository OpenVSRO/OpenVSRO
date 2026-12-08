#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SMagicSkillState (12 bytes, no RTTI; name ours): a value of CIFMagicStateBoard's skill-state map
// (keyed by dwKey), allocated with operator new by AddSkillStateMapping 0x805230 and released with
// free by RemoveSkillStateMapping 0x8052F0.
struct SMagicSkillState
{
    DWORD dwValue;         // +0x00
    DWORD dwKey;           // +0x04 the map key
    BYTE  byCount;         // +0x08 the uses left (DecrementSkillStateCount / RefreshSkillStateCount)
    BYTE  abyPad09[3];     // +0x09
};
C_ASSERT(offsetof(SMagicSkillState, byCount) == 0x08);
C_ASSERT(sizeof(SMagicSkillState) == 0x0C);
