#pragma once

#include <windows.h>

struct IDirect3DTexture9;

// SHitDigitTextures: the textures of one damage-number digit; ten of them in the 0x50-byte block
// at 0x0110AB40 (operator new; LoadHitCountResources 0xA92F70). No RTTI; name ours.
struct SHitDigitTextures
{
    IDirect3DTexture9*  pShadow;    // +0x00 interface\hitcount\hitcount_<digit>_shadow.ddj
    IDirect3DTexture9*  pDigit;     // +0x04 interface\hitcount\hitcount_<digit>.ddj
};
C_ASSERT(sizeof(SHitDigitTextures) == (sizeof(void*) == 8 ? 16 : 0x08));
