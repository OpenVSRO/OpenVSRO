#pragma once

#include "IModData.h"

// ModDataEnvMap (RTTI .?AUModDataEnvMap@@; vftable 0xE0C468/0xE0C474/0xE0C478). An IModData payload for
// an environment-map modifier: four extra words appended after the base payload (exact per-field roles
// are not evident from the serializer; kept as four parameter words). Overrides the destructor,
// Serialize (vslot 3) and DeserializePayload (vslot 4).
struct ModDataEnvMap : public IModData
{
    // 0xC03BD0 (scalar-deleting thunk): only the base vptr reset - no members need teardown.
    // Inlined in the factory CreateModData (0xC0B460).
    ModDataEnvMap() : m_param1(1), m_param2(0x10000), m_param3(1), m_param4(7) { InitDefaults(0x100); }
    virtual ~ModDataEnvMap();
    // 0xC5C430 (vslot 3): base payload, then the four parameter words.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC5C4E0 (vslot 4): base payload, then the four parameter words.
    virtual int DeserializePayload(SModDataArchive* ar);

    int m_param1;   // +0x24
    int m_param2;   // +0x28
    int m_param3;   // +0x2C
    int m_param4;   // +0x30
};

C_ASSERT(offsetof(ModDataEnvMap, m_param1) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(ModDataEnvMap, m_param4) == (sizeof(void*) == 8 ? 52 : 0x30));
C_ASSERT(sizeof(ModDataEnvMap) == (sizeof(void*) == 8 ? 56 : 0x34));
