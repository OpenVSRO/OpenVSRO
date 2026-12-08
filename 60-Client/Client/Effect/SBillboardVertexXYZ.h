#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SBillboardVertexXYZ (no RTTI; name ours): one corner of a CIOBillboard quad drawn in world space
// (FVF 0x102 = D3DFVF_XYZ | D3DFVF_TEX1), 20 bytes.
struct SBillboardVertexXYZ
{
    float x;   // +0x00
    float y;   // +0x04
    float z;   // +0x08
    float u;   // +0x0C
    float v;   // +0x10
};
C_ASSERT(sizeof(SBillboardVertexXYZ) == 0x14);
C_ASSERT(offsetof(SBillboardVertexXYZ, u) == 0x0C);
