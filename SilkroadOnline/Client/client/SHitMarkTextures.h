#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

#include "client/renderer/GfxTypes.h"

// SHitMarkTextures: the 0x20-byte block of hit mark textures (operator new, pointer at 0x0110AB3C;
// LoadHitCountResources 0xA92F70 / ReleaseHitCountResources 0xA934A0), each "_shadow" texture
// before its mark. No RTTI; name ours.
struct SHitMarkTextures
{
    GfxTexture*  apReserved[2];          // +0x00 set to NULL by the loader
    GfxTexture*  pCriticalShadow;        // +0x08 interface\hitcount\critical_shadow.ddj
    GfxTexture*  pCritical;              // +0x0C interface\hitcount\critical.ddj
    GfxTexture*  pBlockingShadow;        // +0x10 interface\hitcount\blocking_shadow.ddj
    GfxTexture*  pBlocking;              // +0x14 interface\hitcount\blocking.ddj
    GfxTexture*  pResistShadow;          // +0x18 interface\hitcount\resist_shadow.ddj
    GfxTexture*  pResist;                // +0x1C interface\hitcount\resist.ddj
};
