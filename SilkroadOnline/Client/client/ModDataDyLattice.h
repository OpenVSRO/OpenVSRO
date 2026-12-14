#pragma once

#include "IModData.h"

// ModDataDyLattice (RTTI .?AUModDataDyLattice@@; vftable 0xE0C4B0). A "dynamic lattice" IModData payload
// that adds no fields of its own: it only re-identifies the vtable and normalises the base
// Serialize/DeserializePayload return value to a boolean. Overrides the destructor, Serialize (vslot 3)
// and DeserializePayload (vslot 4).
struct ModDataDyLattice : public IModData
{
    // 0xC02D20 -> 0xC5ADA0 (scalar-deleting thunk): only the base vptr reset.
    // Inlined in the factory CreateModData (0xC0B460).
    ModDataDyLattice() { InitDefaults(0); }
    virtual ~ModDataDyLattice();
    // 0xC5C710 (vslot 3): forwards to the base and returns success as a boolean.
    virtual int Serialize(SModDataArchive* ar);
    // 0xC5C730 (vslot 4): forwards to the base and returns success as a boolean.
    virtual int DeserializePayload(SModDataArchive* ar);
};

C_ASSERT(sizeof(ModDataDyLattice) == (sizeof(void*) == 8 ? 40 : 0x24));
