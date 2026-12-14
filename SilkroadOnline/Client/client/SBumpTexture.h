#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

class CPrimTexture;

// One bump texture of a ModDataBumpEnv (name ours; pooled: CMemPool "S00022" at 0x1114620, 0x20 bytes):
// the texture file name and the texture primitive (cache kind 4) acquired for it.
struct SBumpTexture
{
    // Inlined in ModDataBumpEnv::SetBumpTexture / DeserializePayload: an empty name, no texture.
    SBumpTexture() : pTexture(NULL) {}

    LString       name;       // +0x00  lower-cased when saved
    CPrimTexture* pTexture;   // +0x1C  released with the entry (CResourceMgr::ReleasePrimitiveRef)
};
C_ASSERT(offsetof(SBumpTexture, pTexture) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(SBumpTexture) == (sizeof(void*) == 8 ? 40 : 0x20));
