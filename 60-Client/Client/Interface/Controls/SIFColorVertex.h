#pragma once

#include <windows.h>  // DWORD
#include <stddef.h>   // offsetof

// SIFColorVertex: one pre-transformed, vertex-coloured interface vertex (FVF D3DFVF_XYZRHW |
// D3DFVF_DIFFUSE = 0x44, stride 20). CIFListCtrl::RenderSelectionRect builds four of them on the stack
// for the selection / hover bar and draws them with DrawPrimitiveUP as a triangle fan.
struct SIFColorVertex
{
    float x;         // +0x00 screen x (pixels)
    float y;         // +0x04 screen y
    float z;         // +0x08 depth (1.0)
    float rhw;       // +0x0C reciprocal w (0.1)
    DWORD dwColor;   // +0x10 diffuse ARGB

    enum { FVF = 0x44 };   // D3DFVF_XYZRHW | D3DFVF_DIFFUSE
};

C_ASSERT(sizeof(SIFColorVertex) == 0x14);
C_ASSERT(offsetof(SIFColorVertex, dwColor) == 0x10);
