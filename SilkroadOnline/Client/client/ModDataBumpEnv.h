#pragma once

#include "ModDataEnvMap.h"   // base
#include "BSLib/PoolStl.h"   // LVector, LString

struct SBumpTexture;

// ModDataBumpEnv (RTTI .?AUModDataBumpEnv@@; vftable 0xE0C5DC) : ModDataEnvMap. The modifier data of a
// bump-mapped environment map (CRTModBumpEnv): six bump parameters after the environment-map words and
// a list of pooled bump textures. Overrides the destructor (slot 0), Serialize (slot 3) and
// DeserializePayload (slot 4). Pooled: CMemPool "S00031" at 0x1113D28 (ModDataFactory.cpp).
struct ModDataBumpEnv : public ModDataEnvMap
{
    // 0xC09F60 (reached through the factory's pool New 0xC0A590).
    ModDataBumpEnv();
    // 0xC5FB50 (scalar deleting destructor 0xC0A010): release every bump texture and its entry.
    virtual ~ModDataBumpEnv();
    // 0xC5EE60 (slot 3): the environment-map payload, the six parameters, the texture count, then per
    // texture a present byte and (when present) its lower-cased name.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC62CF0 (slot 4): the reverse of Serialize; each present texture is acquired (SetBumpTexture).
    virtual int DeserializePayload(SModDataArchive* ar);

    // 0xC5FED0: (re)acquire the texture named *pName for entry nIndex (creating the entry when empty) and
    // store the name. 0 when the texture cannot be acquired.
    int SetBumpTexture(unsigned int nIndex, const LString* pName);
    // 0xC62C80: nCount entries, all empty.
    void ResizeBumpTextures(int nCount);

    float m_fBump34;                                // +0x34  ctor 0.5
    float m_fBump38;                                // +0x38  ctor 0
    float m_fBump3C;                                // +0x3C  ctor 0
    float m_fBump40;                                // +0x40  ctor 0.5
    float m_fBump44;                                // +0x44  ctor 4.0
    float m_fBump48;                                // +0x48  ctor 1.0
    LVector<SBumpTexture*>::Type m_bumpTextures;    // +0x4C  owned pooled entries (NULL = none)
};

C_ASSERT(offsetof(ModDataBumpEnv, m_fBump34) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(offsetof(ModDataBumpEnv, m_fBump48) == (sizeof(void*) == 8 ? 76 : 0x48));
C_ASSERT(offsetof(ModDataBumpEnv, m_bumpTextures) == (sizeof(void*) == 8 ? 80 : 0x4C));
C_ASSERT(sizeof(ModDataBumpEnv) == (sizeof(void*) == 8 ? 104 : 0x5C));
