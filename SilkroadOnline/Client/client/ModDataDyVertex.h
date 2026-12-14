#pragma once

#include "IModData.h"

// ModDataDyVertex (RTTI .?AUModDataDyVertex@@; vftable 0xE0C480). A "dynamic vertex" IModData payload
// that adds no fields of its own: it only re-identifies the vtable and normalises the base
// Serialize/DeserializePayload return value to a boolean. Overrides the destructor, Serialize (vslot 3)
// and DeserializePayload (vslot 4).
struct ModDataDyVertex : public IModData
{
    // 0xC02C60 -> 0xC5AD80 (scalar-deleting thunk): only the base vptr reset.
    // Inlined in the factory CreateModData (0xC0B460).
    ModDataDyVertex() { InitDefaults(0); }
    virtual ~ModDataDyVertex();
    // 0xC5C690 (vslot 3): forwards to the base and returns success as a boolean.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC5C6B0 (vslot 4): forwards to the base and returns success as a boolean.
    virtual int DeserializePayload(SModDataArchive* ar);
};

C_ASSERT(sizeof(ModDataDyVertex) == (sizeof(void*) == 8 ? 40 : 0x24));
