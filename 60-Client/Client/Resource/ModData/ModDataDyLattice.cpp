#include "ModDataDyLattice.h"

// 0xC02D20 -> 0xC5ADA0: empty body - the base vptr reset is compiler-emitted; no members to free.
ModDataDyLattice::~ModDataDyLattice()
{
}

// 0xC5C710 (vslot 3)
int ModDataDyLattice::Serialize(SModDataArchive* ar)
{
    return IModData::Serialize(ar) != 0;
}

// 0xC5C730 (vslot 4)
int ModDataDyLattice::DeserializePayload(SModDataArchive* ar)
{
    return IModData::DeserializePayload(ar) != 0;
}
