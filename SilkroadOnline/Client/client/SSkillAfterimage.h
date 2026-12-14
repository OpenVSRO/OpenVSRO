#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

struct IDirect3DTexture9;

// SSkillAfterimage: the 0x18-byte weapon afterimage block of a skill effect definition (SSkillEffectDef
// +0x84 and +0xA0; ReadSkillEffectRecord 0xA9C470 fills the first and copies it into the second with
// its own file; CICUser::OnPendingStateEntered hands the fields to the model's afterimage starters).
// No RTTI; name ours.
struct SSkillAfterimage
{
    LString*           pFile;          // +0x00 interned lower-case file name, NULL for "none"
    BYTE               byKey;          // +0x04 afterimage key
    BYTE               abReserved05[3];
    DWORD              dwColor;        // +0x08 a,r,g,b (ReadPackedEffectColor)
    DWORD              dwBlend;        // +0x0C g_mapEffectBlend value
    LString*           pTextureName;   // +0x10 "textures\<name>" of Particles.pk2, NULL for "none"
    IDirect3DTexture9* pTexture;       // +0x14 held in the particle texture cache
};
C_ASSERT(sizeof(SSkillAfterimage) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(SSkillAfterimage, dwColor) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(SSkillAfterimage, pTextureName) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SSkillAfterimage, pTexture) == (sizeof(void*) == 8 ? 32 : 0x14));
