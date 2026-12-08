#include "ModDataDyJoint.h"

// 0xC02CC0 -> 0xC5AD90: empty body - the base vptr reset is compiler-emitted; no members to free.
ModDataDyJoint::~ModDataDyJoint()
{
}

// 0xC5C6D0 (vslot 3)
int ModDataDyJoint::Serialize(SModDataArchive* ar)
{
    return IModData::Serialize(ar) != 0;
}

// 0xC5C6F0 (vslot 4)
int ModDataDyJoint::DeserializePayload(SModDataArchive* ar)
{
    return IModData::DeserializePayload(ar) != 0;
}
