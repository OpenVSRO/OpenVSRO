#pragma once

#include "IModData.h"
#include "BSLib/PoolStl.h"   // LString (pooled narrow SSO string)

// ModDataMultiTexRev (RTTI .?AUModDataMultiTexRev@@; vftable 0xE0C5B8). The "reversed" multi-texture
// variant: same payload layout and same serialization as ModDataMultiTex (leading index, texture name,
// trailing option), distinct only in RTTI/vtable identity. Overrides the destructor, Serialize
// (vslot 3) and DeserializePayload (vslot 4); CopyPayload and OnSlot1 are inherited unchanged.
struct ModDataMultiTexRev : public IModData
{
    // 0xC07040 (scalar-deleting thunk inlines the base vptr reset + LString teardown).
    // Inlined in the factory CreateModData (0xC0B460): the defaults, texture index 0, an empty name,
    // option 0x80000000.
    ModDataMultiTexRev() : m_texIndex(0), m_option(0x80000000) { InitDefaults(0x100); }
    virtual ~ModDataMultiTexRev();
    // 0xC5ECC0 (vslot 3): base payload, then m_texIndex, the name (length + bytes), m_option.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC61430 (vslot 4): base payload, then m_texIndex, the name, m_option.
    virtual int DeserializePayload(SModDataArchive* ar);

    int     m_texIndex;   // +0x24: written/read before the name
    LString m_name;       // +0x28: texture name (narrow, pooled SSO; sizeof 0x1C)
    int     m_option;     // +0x44: written/read after the name
};

C_ASSERT(offsetof(ModDataMultiTexRev, m_texIndex) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataMultiTexRev, m_name) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(ModDataMultiTexRev, m_option) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(sizeof(ModDataMultiTexRev) == (sizeof(void*) == 8 ? 88 : 0x48));
