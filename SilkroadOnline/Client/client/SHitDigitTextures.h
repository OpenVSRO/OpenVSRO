#pragma once

#include <windows.h>

#include "client/renderer/GfxTypes.h"

// SHitDigitTextures: the textures of one damage-number digit; ten of them in the 0x50-byte block
// at 0x0110AB40 (operator new; LoadHitCountResources 0xA92F70). No RTTI; name ours.
struct SHitDigitTextures
{
    GfxTexture*  pShadow;    // +0x00 interface\hitcount\hitcount_<digit>_shadow.ddj
    GfxTexture*  pDigit;     // +0x04 interface\hitcount\hitcount_<digit>.ddj
};
