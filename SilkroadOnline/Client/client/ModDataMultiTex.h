#pragma once

#include "IModData.h"
#include "BSLib/PoolStl.h"   // LString (pooled narrow SSO string)

// ModDataMultiTex (RTTI .?AUModDataMultiTex@@; vftable 0xE0C5A0). An IModData payload that carries a
// multi-texture reference: a leading index, a texture name and a trailing option word, all appended
// after the base payload. Overrides the destructor, Serialize (vslot 3) and DeserializePayload
// (vslot 4); CopyPayload (vslot 2) and OnSlot1 are inherited unchanged.
struct ModDataMultiTex : public IModData
{
    // 0xC06FF0 (scalar-deleting thunk inlines the base vptr reset + LString teardown).
    // Inlined in the factory CreateModData (0xC0B460): the defaults, texture index 0, an empty name,
    // option 0x80000000.
    ModDataMultiTex() : m_texIndex(0), m_option(0x80000000) { InitDefaults(0x100); }
    virtual ~ModDataMultiTex();
    // 0xC5EB20 (vslot 3): base payload, then m_texIndex, the name (length + bytes), m_option.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC613B0 (vslot 4): base payload, then m_texIndex, the name, m_option.
    virtual int DeserializePayload(SModDataArchive* ar);

    int     m_texIndex;   // +0x24: written/read before the name
    LString m_name;       // +0x28: texture name (narrow, pooled SSO; sizeof 0x1C)
    int     m_option;     // +0x44: written/read after the name
};

C_ASSERT(offsetof(ModDataMultiTex, m_texIndex) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataMultiTex, m_name) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(ModDataMultiTex, m_option) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(sizeof(ModDataMultiTex) == (sizeof(void*) == 8 ? 88 : 0x48));
