#pragma once

// SDistortionVertex - one grid vertex drawn by CScreenDistortion (FVF D3DFVF_XYZRHW | D3DFVF_TEX1,
// stride 24). Screen-space transformed position plus a texture coordinate into the scene texture.
struct SDistortionVertex
{
    float x;    // +0x00  screen x (pixels)
    float y;    // +0x04  screen y (pixels)
    float z;    // +0x08  const 1.0 (set once in CreateGrid)
    float rhw;  // +0x0C  const 1.0 (set once in CreateGrid)
    float u;    // +0x10  texture coordinate u (0..1)
    float v;    // +0x14  texture coordinate v (0..1)
};

static_assert(sizeof(SDistortionVertex) == 0x18, "the vertex format");
