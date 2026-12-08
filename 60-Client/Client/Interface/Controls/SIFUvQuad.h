#pragma once

#include <stddef.h>   // offsetof

// SIFUvQuad: the texture coordinates of a window quad, corner by corner (top-left, top-right,
// bottom-right, bottom-left). CIFWnd keeps the current one at +0x22C (default {0,0, 1,0, 1,1, 0,1})
// and its animation frames as an LVector<SIFUvQuad> at +0x35C (element size 32: the vector's
// deallocation size is 32 * capacity, and AdvanceAnimationFrame copies 8 floats per frame).
struct SIFUvQuad
{
    float uTL, vTL;   // +0x00 top-left
    float uTR, vTR;   // +0x08 top-right
    float uBR, vBR;   // +0x10 bottom-right
    float uBL, vBL;   // +0x18 bottom-left
};

C_ASSERT(sizeof(SIFUvQuad) == 0x20);
C_ASSERT(offsetof(SIFUvQuad, uBR) == 0x10);
C_ASSERT(offsetof(SIFUvQuad, vBL) == 0x1C);
