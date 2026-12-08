#pragma once

#include <windows.h>
#include <stddef.h>

// One position keyframe of SCameraVecTrack (0x10): a point plus its time (no RTTI, the name is ours).
struct SPosKey
{
    float x, y, z;   // +0x00
    float time;      // +0x0C
};

C_ASSERT(offsetof(SPosKey, time) == 0x0C);
C_ASSERT(sizeof(SPosKey)         == 0x10);
