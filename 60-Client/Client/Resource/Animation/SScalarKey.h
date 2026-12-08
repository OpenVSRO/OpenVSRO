#pragma once

#include <windows.h>
#include <stddef.h>

// One scalar keyframe of SCameraScalarTrack (0x08): a value plus its time (no RTTI, the name is ours).
struct SScalarKey
{
    float value;     // +0x00
    float time;      // +0x04
};

C_ASSERT(offsetof(SScalarKey, time) == 0x04);
C_ASSERT(sizeof(SScalarKey)         == 0x08);
