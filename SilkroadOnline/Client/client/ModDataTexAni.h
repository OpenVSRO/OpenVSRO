#pragma once

#include "IModData.h"

// ModDataTexAni (RTTI .?AUModDataTexAni@@; vftable 0xE0C4E0). An IModData payload for a texture-animation
// modifier: five scalar parameters plus a 4x4 texture-transform matrix, appended after the base payload.
// Overrides the constructor, destructor, Serialize (vslot 3) and DeserializePayload (vslot 4).
struct ModDataTexAni : public IModData
{
    // 0xC04330: seed the base header/payload and the animation fields (see the .cpp for the quirk).
    ModDataTexAni();
    // 0xC043C0 (scalar-deleting thunk): only the base vptr reset - no members need teardown.
    virtual ~ModDataTexAni();
    // 0xC5D480 (vslot 3): base payload, five parameter words, then the 64-byte matrix.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC5C5A0 (vslot 4): base payload, five parameter words, then the 64-byte matrix.
    virtual int DeserializePayload(SModDataArchive* ar);

    float m_animParam0;    // +0x24: constructed to 0.0
    int   m_animParam1;    // +0x28: constructed to 1
    int   m_animParam2;    // +0x2C: constructed to 1
    int   m_animParam3;    // +0x30: constructed to 1
    int   m_animParam4;    // +0x34: constructed to 1
    float m_texMatrix[16]; // +0x38: 4x4 texture-transform matrix (64 bytes)
};

C_ASSERT(offsetof(ModDataTexAni, m_animParam0) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataTexAni, m_animParam4) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(offsetof(ModDataTexAni, m_texMatrix) == (sizeof(void*) == 8 ? 60 : 0x38));
C_ASSERT(sizeof(ModDataTexAni) == (sizeof(void*) == 8 ? 128 : 0x78));
