#pragma once

#include "IModData.h"

// ModDataDyJoint (RTTI .?AUModDataDyJoint@@; vftable 0xE0C498). A "dynamic joint" IModData payload that
// adds no fields of its own: it only re-identifies the vtable and normalises the base
// Serialize/DeserializePayload return value to a boolean. Overrides the destructor, Serialize (vslot 3)
// and DeserializePayload (vslot 4).
struct ModDataDyJoint : public IModData
{
    // 0xC02CC0 -> 0xC5AD90 (scalar-deleting thunk): only the base vptr reset.
    // Inlined in the factory CreateModData (0xC0B460).
    ModDataDyJoint() { InitDefaults(0); }
    virtual ~ModDataDyJoint();
    // 0xC5C6D0 (vslot 3): forwards to the base and returns success as a boolean.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC5C6F0 (vslot 4): forwards to the base and returns success as a boolean.
    virtual int DeserializePayload(SModDataArchive* ar);
};

C_ASSERT(sizeof(ModDataDyJoint) == (sizeof(void*) == 8 ? 40 : 0x24));
