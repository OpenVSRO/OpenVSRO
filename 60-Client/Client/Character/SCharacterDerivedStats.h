#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCharacterDerivedStats: the local character's derived stats, CCharacterDependentData +0x200
// (inlined accessor 0x987090), read by CICPlayer::LoadReferenceData. The constructor leaves the block
// uninitialised (zeroed here). 0x24 bytes; the first 0x18 bytes are not read by ported code yet.
struct SCharacterDerivedStats
{
    DWORD dwValue00;     // +0x00
    DWORD dwValue04;     // +0x04
    DWORD dwValue08;     // +0x08
    DWORD dwValue0C;     // +0x0C
    DWORD dwValue10;     // +0x10
    DWORD dwValue14;     // +0x14
    DWORD dwMaxHealth;   // +0x18
    DWORD dwMaxMana;     // +0x1C
    WORD  wStrength;     // +0x20
    WORD  wIntellect;    // +0x22

    // The four WORDs packed in dwValue10 / dwValue14 (CIFPlayerMiniInfo reads them as WORDs): the
    // physical / magical defence and the hit / parry rate. (+0x00 .. +0x0C: the physical attack
    // min / max, the magical attack min / max.)
    WORD  GetPhysicalDefense() const { return LOWORD(dwValue10); }   // +0x10
    WORD  GetMagicalDefense() const  { return HIWORD(dwValue10); }   // +0x12
    WORD  GetHitRate() const         { return LOWORD(dwValue14); }   // +0x14
    WORD  GetParryRate() const       { return HIWORD(dwValue14); }   // +0x16
};
C_ASSERT(sizeof(SCharacterDerivedStats) == 0x24);
C_ASSERT(offsetof(SCharacterDerivedStats, dwMaxHealth) == 0x18);
C_ASSERT(offsetof(SCharacterDerivedStats, wIntellect)  == 0x22);
