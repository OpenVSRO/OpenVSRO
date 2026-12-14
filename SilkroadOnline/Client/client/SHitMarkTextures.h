#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

struct IDirect3DTexture9;

// SHitMarkTextures: the 0x20-byte block of hit mark textures (operator new, pointer at 0x0110AB3C;
// LoadHitCountResources 0xA92F70 / ReleaseHitCountResources 0xA934A0), each "_shadow" texture
// before its mark. No RTTI; name ours.
struct SHitMarkTextures
{
    IDirect3DTexture9*  apReserved[2];          // +0x00 set to NULL by the loader
    IDirect3DTexture9*  pCriticalShadow;        // +0x08 interface\hitcount\critical_shadow.ddj
    IDirect3DTexture9*  pCritical;              // +0x0C interface\hitcount\critical.ddj
    IDirect3DTexture9*  pBlockingShadow;        // +0x10 interface\hitcount\blocking_shadow.ddj
    IDirect3DTexture9*  pBlocking;              // +0x14 interface\hitcount\blocking.ddj
    IDirect3DTexture9*  pResistShadow;          // +0x18 interface\hitcount\resist_shadow.ddj
    IDirect3DTexture9*  pResist;                // +0x1C interface\hitcount\resist.ddj
};
C_ASSERT(sizeof(SHitMarkTextures) == (sizeof(void*) == 8 ? 64 : 0x20));
C_ASSERT(offsetof(SHitMarkTextures, pCriticalShadow) == (sizeof(void*) == 8 ? 16 : 0x08));
