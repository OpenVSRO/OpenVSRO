#pragma once

#include <stddef.h>   // offsetof

// SIFVertex: one pre-transformed interface vertex (FVF D3DFVF_XYZRHW | D3DFVF_TEX1 = 0x104, stride 24).
// CIFWnd keeps ten of them at +0x24C: vertices 0..3 are the textured fill quad drawn as a triangle fan
// (RenderTextBoardGeometry), 4 repeats the first texture coordinate, and 5..8 are the flat-colour quad
// drawn by DrawFlatBuffered (9 closes the outline).
struct SIFVertex
{
    float x;     // +0x00 screen x (pixels, -0.5 texel alignment applied by RebuildGeometry)
    float y;     // +0x04 screen y
    float z;     // +0x08 depth (1.0 by default; SetGeometryDepthRecursively overrides it)
    float rhw;   // +0x0C reciprocal w (0.1)
    float u;     // +0x10 texture coordinate
    float v;     // +0x14
};

C_ASSERT(sizeof(SIFVertex) == 0x18);
C_ASSERT(offsetof(SIFVertex, z) == 0x08);
C_ASSERT(offsetof(SIFVertex, u) == 0x10);
