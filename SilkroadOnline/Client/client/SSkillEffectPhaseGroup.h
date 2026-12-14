#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "SSkillEffectPhase.h"

// SSkillEffectPhaseGroup: a group of effect entries of one phase of a skill effect definition
// (an SSkillEffectPhaseTable of SSkillEffectDef::apPhaseTables; created by ReadSkillObjectEffectRecord
// 0xA9D0F0, deleted by CGlobalEffectManager::ClearSkillEffectTables 0xA991C0). No RTTI; name ours.
struct SSkillEffectPhaseGroup
{
    bool                                bHasKeyEntry;   // +0x00 an entry has FLAG_KEY (FinalizeSkillEffectTables)
    BYTE                                abReserved01[3];
    LVector<SSkillEffectPhase>::Type    vecPhase;       // +0x04
};
C_ASSERT(sizeof(SSkillEffectPhaseGroup) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SSkillEffectPhaseGroup, vecPhase) == (sizeof(void*) == 8 ? 8 : 0x04));
