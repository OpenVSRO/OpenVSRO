#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CICharactor;

// SParticleObjCreateParam: the creation argument of a CIParticleObj (CIEntity::OnCreate, slot 7;
// CIParticleObj::OnCreate 0x9C5340 reads both fields). The particles start at the source character
// and use the skill row named by the item's code name.
struct SParticleObjCreateParam
{
    DWORD           dwItemId;   // +0x00 item ref id (CGlobalDataManager::GetItemData)
    CICharactor*    pSource;    // +0x04 the character the particles start from
};
C_ASSERT(offsetof(SParticleObjCreateParam, pSource) == (sizeof(void*) == 8 ? 8 : 0x04));
