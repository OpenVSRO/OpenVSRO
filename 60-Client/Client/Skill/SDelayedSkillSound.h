#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString

// SDelayedSkillSound (no RTTI; name ours): a start / end sound of a skill effect entry that plays after the
// entry's delay (SSkillEffectPhase::wColumn10 ms): the 0x18-byte element of CIDecoSkill's delayed-sound list
// (+0xAC; a list node is 0x20 bytes). CIDecoSkill::PlaySkillSounds queues it at the caster's position,
// CIDecoSkill::UpdateActiveEffects counts the time up and plays it once (the node stays in the list).
struct SDelayedSkillSound
{
    const LString* pSound;      // +0x00 the interned sound file (SSkillEffectPhase::pSound98 / pSound9C)
    D3DXVECTOR3    vPosition;   // +0x04 the caster's world position when it was queued
    DWORD          dwElapsed;   // +0x10 ms counted so far
    DWORD          dwDelay;     // +0x14 ms until it plays
};
C_ASSERT(sizeof(SDelayedSkillSound) == 0x18);
C_ASSERT(offsetof(SDelayedSkillSound, vPosition) == 0x04);
C_ASSERT(offsetof(SDelayedSkillSound, dwElapsed) == 0x10);
C_ASSERT(offsetof(SDelayedSkillSound, dwDelay)   == 0x14);
