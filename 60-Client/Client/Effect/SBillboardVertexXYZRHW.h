#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SBillboardVertexXYZRHW (no RTTI; name ours): one corner of a CIOBillboard quad drawn in screen space
// (FVF 0x104 = D3DFVF_XYZRHW | D3DFVF_TEX1), 24 bytes.
struct SBillboardVertexXYZRHW
{
    float x;     // +0x00 screen x
    float y;     // +0x04 screen y
    float z;     // +0x08 depth
    float rhw;   // +0x0C
    float u;     // +0x10
    float v;     // +0x14
};
C_ASSERT(sizeof(SBillboardVertexXYZRHW) == 0x18);
C_ASSERT(offsetof(SBillboardVertexXYZRHW, rhw) == 0x0C);
C_ASSERT(offsetof(SBillboardVertexXYZRHW, u)   == 0x10);
