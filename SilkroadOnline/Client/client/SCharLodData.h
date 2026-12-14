#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString, LWString

// SCharLodData: the 0x44-byte character effect record, one "#section characterInfo" row of
// textdata\skilleffect.txt (ReadCharacterEffectRecord 0xA9AE80), filed under the ref object id of
// every character it names (RegisterCharacterEffect 0xA9AE30) and owned by the record list of
// GlobalEffectManager.cpp. CICharactor holds it at +0x728 (m_pLodData; CGlobalEffectManager::
// FindCharLodData). The strings are the interned copies of GlobalEffectManager.cpp (never freed).
// No RTTI; name ours.
struct SCharLodData
{
    const LWString* pName;           // +0x00  column 1: the character code name (a "NAME001~005" range
                                     //        names NAME001 .. NAME005); spawn effect EFFECT_AM_<name>
    const LWString* pSoundClass;     // +0x04  column 2: the effect-sound class of the model (the first part
                                     //        of its cue keys); copied into CICharactor::m_pSoundClass
    float    fHeight;                // +0x08  column 3 / 2: model height; CICharactor::GetScaledHeight
                                     //        multiplies it by the scale
    D3DXVECTOR3 vEffectOffset;       // +0x0C  column 9: effect origin offset (CICharactor::ComputeEffectOrigin):
                                     //        x, height, distance ("none": 0)
    BYTE     byRideMode;             // +0x18  column 4 (none / RT_FIXED / RT_DUMMY): CICharactor::m_byRideMode
                                     //        of the ride CICMonster::ReadSpawnData creates
    BYTE     reserved_19[3];         // +0x19
    LString* pHitEffectFile;         // +0x1C  column 10: "hiteffect\<name>.efp" (NULL for "none")
    LString* pHitEffectFile2;        // +0x20  with column 10: "hiteffect\hit_2_greenblood.efp"
    LString* pRideModelFile;         // +0x24  column 5 (lower case): model of the ride the character is
                                     //        spawned on (CICMonster::ReadSpawnData); non-NULL: a rider
                                     //        shows its ride (CICharactor::GetDisplayCharacter)
    LString* pModelFile28;           // +0x28  column 6 (lower case; a model file, checked like column 5)
    const LWString* pName2C;         // +0x2C  column 7 (NULL for "none")
    LString* pEffectBoneName;        // +0x30  column 8: bone of the effect origin (NULL = the model origin)
    LString* pSoundName;             // +0x34  with flag 2 of column 12: looping sound of the model (played
                                     //        on load, stopped on removal)
    BYTE     byDisplayEffect;        // +0x38  column 11 (none / DEFFECT_FLASH)
    BYTE     byFlags;                // +0x39  column 12: bit 0 (0x01): turns world option 25 on while the
                                     //        model lives; bit 2 (0x04): always full detail (LOD 0)
    BYTE     reserved_3A[2];         // +0x3A
    DWORD    dwSpawnEffectId;        // +0x3C  effect started on spawn (CICharactor::ApplySpawnPosition):
                                     //        the id of EFFECT_AM_<name> (FinalizeSkillEffectTables)
    short    nConfiguredHeight;      // +0x40  column 13: CICharactor::GetConfiguredHeight
    BYTE     reserved_42[2];         // +0x42
};
C_ASSERT(sizeof(SCharLodData) == (sizeof(void*) == 8 ? 112 : 0x44));
C_ASSERT(offsetof(SCharLodData, pSoundClass) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SCharLodData, fHeight) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SCharLodData, vEffectOffset) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(SCharLodData, byRideMode) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(SCharLodData, pHitEffectFile) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SCharLodData, pHitEffectFile2) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(SCharLodData, pRideModelFile) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(SCharLodData, pModelFile28) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(SCharLodData, pName2C) == (sizeof(void*) == 8 ? 72 : 0x2C));
C_ASSERT(offsetof(SCharLodData, pEffectBoneName) == (sizeof(void*) == 8 ? 80 : 0x30));
C_ASSERT(offsetof(SCharLodData, pSoundName) == (sizeof(void*) == 8 ? 88 : 0x34));
C_ASSERT(offsetof(SCharLodData, byDisplayEffect) == (sizeof(void*) == 8 ? 96 : 0x38));
C_ASSERT(offsetof(SCharLodData, byFlags) == (sizeof(void*) == 8 ? 97 : 0x39));
C_ASSERT(offsetof(SCharLodData, dwSpawnEffectId) == (sizeof(void*) == 8 ? 100 : 0x3C));
C_ASSERT(offsetof(SCharLodData, nConfiguredHeight) == (sizeof(void*) == 8 ? 104 : 0x40));
