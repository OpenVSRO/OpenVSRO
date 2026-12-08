#pragma once

// VideoFontResource.h: SVideoFontResource, one of the five font files of CLBaseVideo (+0x99C, 0x201
// bytes each, byte aligned). No name in the binary (names ours). Added by 0xBAD320 (AddFontResourceA
// of directory + file name; no caller), removed by the CLBaseVideo destructor.

#include <windows.h>

struct SVideoFontResource
{
    BYTE    bAdded;             // +000 szPath was added with AddFontResourceA
    char    szPath[512];        // +001
};

C_ASSERT(sizeof(SVideoFontResource) == 0x201);
