#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIFDualTexVertex: one pre-transformed interface vertex with two texture-coordinate sets (FVF
// D3DFVF_XYZRHW | D3DFVF_TEX2 = 0x204, stride 32). CIFStaticWithPictureClip::DispatchEnabledPhases builds
// four of them on the stack (stage 0: the window's picture, stage 1: the clip mask) and draws them with
// DrawPrimitiveUP as a triangle fan.
struct SIFDualTexVertex
{
    float x;     // +0x00 screen x (pixels)
    float y;     // +0x04 screen y
    float z;     // +0x08 depth (1.0)
    float rhw;   // +0x0C reciprocal w (0.1)
    float u0;    // +0x10 stage-0 texture coordinate
    float v0;    // +0x14
    float u1;    // +0x18 stage-1 texture coordinate
    float v1;    // +0x1C

    enum { FVF = 0x204 };   // D3DFVF_XYZRHW | D3DFVF_TEX2
};

C_ASSERT(sizeof(SIFDualTexVertex) == 0x20);
C_ASSERT(offsetof(SIFDualTexVertex, u1) == 0x18);
