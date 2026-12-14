#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString, LVector
#include "SSkillAfterimage.h"

struct SSkillEffectPhase;
struct SSkillEffectPhaseTable;
struct SSkillLight;

// SSkillEffectDef: the 0xFC-byte skill effect definition of the "#section skilleffectset" /
// "skillaniset" rows of textdata\skilleffect.txt (created zeroed by CreateSkillEffectRecord 0xA9C090
// for ReadSkillEffectRecord 0xA9C470 / ReadSkillObjectEffectRecord 0xA9D0F0), filed by name in
// g_sSkillEffMapStr and by id in the skill-effect table, freed by ClearSkillEffectTables 0xA991C0.
// Trivially destructible (freed with operator delete; the LString* members are not freed). No
// RTTI; name ours. The column fields of the skillaniset row (ReadSkillEffectRecord) are named after
// their column; the meaning of the plain numbers is not known yet.
struct SSkillEffectDef
{
    enum { PHASE_COUNT = 10, ANIMATION_GROUP_COUNT = 6, ANIMATION_GROUP_SIZE = 9 };
    // Values of byVisualKind (g_mapEffectResourceType).
    enum { VISUAL_MODEL = 1, VISUAL_EFFECT = 2 };
    // The phase whose first entry's repeat count CIParticleObj uses.
    enum { PHASE_PARTICLE = 6 };

    BYTE                                    byLevel;             // +0x00 a number; compared between the skill
                                                                 //       decorations of a character (the highest wins)
    bool                                    bColumn01;           // +0x01 TRUE / FALSE (g_mapEffectBool)
    BYTE                                    byColumn02;          // +0x02 a number
    BYTE                                    byReserved03;
    LString*                                pFile04;             // +0x04 interned lower-case file name
    BYTE                                    abAnimationCount[ANIMATION_GROUP_COUNT];    // +0x08
    WORD                                    aawAnimation[ANIMATION_GROUP_COUNT][ANIMATION_GROUP_SIZE];
                                                                 // +0x0E g_mapEffectAnimation values,
                                                                 //       a comma-separated list per column
    BYTE                                    byKeyEntryCount;     // +0x7A entries with FLAG_KEY (FinalizeSkillEffectTables)
    BYTE                                    byReserved7B;
    DWORD                                   dwReserved7C;        // +0x7C
    LString*                                pName80;             // +0x80 interned name (case kept), NULL for "none"
    SSkillAfterimage                        afterimage;          // +0x84 (afterimage.pTextureName +0x94 / pTexture +0x98)
    SSkillLight*                            pLight;              // +0x9C g_sSkillLightMap entry, NULL for "none" / unknown
    SSkillAfterimage                        afterimage2;         // +0xA0 afterimage's values with its own file
    DWORD                                   dwB8;                // +0xB8 0
    SSkillEffectPhaseTable*                 apPhaseTables[PHASE_COUNT]; // +0xBC per phase (SSkillEffectPhase::byAniType),
                                                                 //       NULL when none
    LString*                                pFileE4;             // +0xE4 interned lower-case file of Media.pk2
    LString*                                pFileE8;             // +0xE8 interned lower-case file of Media.pk2
    BYTE                                    byVisualKind;        // +0xEC g_mapEffectResourceType of pVisualFile's extension
                                                                 //       (1 bsr: a model, 2 efp: an effect; CISkillObj)
    BYTE                                    abReservedED[3];
    LString*                                pVisualFile;         // +0xF0 interned file name (case kept), NULL for "none"
    SSkillEffectPhase*                      pLightPhase;         // +0xF4 the last entry of type 7..11
    BYTE                                    byRotation;          // +0xF8 g_mapEffectRotation value
    bool                                    bColumnF9;           // +0xF9 a number, nonzero
    bool                                    bColumnFA;           // +0xFA a number, nonzero
    BYTE                                    byReservedFB;
};
C_ASSERT(sizeof(SSkillEffectDef) == (sizeof(void*) == 8 ? 368 : 0xFC));
C_ASSERT(offsetof(SSkillEffectDef, pFile04) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SSkillEffectDef, abAnimationCount) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SSkillEffectDef, aawAnimation) == (sizeof(void*) == 8 ? 22 : 0x0E));
C_ASSERT(offsetof(SSkillEffectDef, byKeyEntryCount) == (sizeof(void*) == 8 ? 130 : 0x7A));
C_ASSERT(offsetof(SSkillEffectDef, pName80) == (sizeof(void*) == 8 ? 136 : 0x80));
C_ASSERT(offsetof(SSkillEffectDef, afterimage) == (sizeof(void*) == 8 ? 144 : 0x84));
C_ASSERT(offsetof(SSkillEffectDef, pLight) == (sizeof(void*) == 8 ? 184 : 0x9C));
C_ASSERT(offsetof(SSkillEffectDef, afterimage2) == (sizeof(void*) == 8 ? 192 : 0xA0));
C_ASSERT(offsetof(SSkillEffectDef, dwB8) == (sizeof(void*) == 8 ? 232 : 0xB8));
C_ASSERT(offsetof(SSkillEffectDef, apPhaseTables) == (sizeof(void*) == 8 ? 240 : 0xBC));
C_ASSERT(offsetof(SSkillEffectDef, pFileE4) == (sizeof(void*) == 8 ? 320 : 0xE4));
C_ASSERT(offsetof(SSkillEffectDef, byVisualKind) == (sizeof(void*) == 8 ? 336 : 0xEC));
C_ASSERT(offsetof(SSkillEffectDef, pVisualFile) == (sizeof(void*) == 8 ? 344 : 0xF0));
C_ASSERT(offsetof(SSkillEffectDef, pLightPhase) == (sizeof(void*) == 8 ? 352 : 0xF4));
C_ASSERT(offsetof(SSkillEffectDef, byRotation) == (sizeof(void*) == 8 ? 360 : 0xF8));
