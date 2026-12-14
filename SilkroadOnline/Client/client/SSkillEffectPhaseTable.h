#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector

struct SSkillEffectPhaseGroup;

// SSkillEffectPhaseTable: the 0x14-byte entry tables of one phase of a skill effect definition
// (SSkillEffectDef::apPhaseTables; created by ReadSkillObjectEffectRecord 0xA9D0F0 with operator new,
// freed by CGlobalEffectManager::ClearSkillEffectTables 0xA991C0). The groups are indexed by a
// row's group column (missing ones NULL); a row with group -1 goes to pDefaultGroup. No RTTI; name
// ours.
struct SSkillEffectPhaseTable
{
    // (VC8 does not zero the members of new T() for a class with a vector member.)
    SSkillEffectPhaseTable() : pDefaultGroup(NULL) {}

    LVector<SSkillEffectPhaseGroup*>::Type  vecGroups;       // +0x00
    SSkillEffectPhaseGroup*                 pDefaultGroup;   // +0x10 never finalised (nothing reads it); freed with the table
};
C_ASSERT(sizeof(SSkillEffectPhaseTable) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SSkillEffectPhaseTable, pDefaultGroup) == (sizeof(void*) == 8 ? 24 : 0x10));
