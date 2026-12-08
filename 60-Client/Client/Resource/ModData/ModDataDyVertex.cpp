#include "ModDataDyVertex.h"

// 0xC02C60 -> 0xC5AD80: empty body - the base vptr reset is compiler-emitted; no members to free.
ModDataDyVertex::~ModDataDyVertex()
{
}

// 0xC5C690 (vslot 3)
int ModDataDyVertex::Serialize(SModDataArchive* ar)
{
    return IModData::Serialize(ar) != 0;
}

// 0xC5C6B0 (vslot 4)
int ModDataDyVertex::DeserializePayload(SModDataArchive* ar)
{
    return IModData::DeserializePayload(ar) != 0;
}
