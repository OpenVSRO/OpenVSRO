#pragma once

#include <stddef.h>   // offsetof
#include <windows.h>
#include <d3d9.h>

// SMinimapTileVertex: one pre-transformed vertex of a CIFMinimap map tile (no RTTI, the name is ours).
// D3DFVF_XYZRHW | D3DFVF_TEX2, 32 bytes: texture stage 0 is the round minimap mask (its coordinates
// are the vertex's place inside the map view), stage 1 the region tile (its coordinates the visible
// part of the tile). CIFMinimap::DispatchEnabledPhases (0x662BD0) draws four of them as a triangle fan.
struct SMinimapTileVertex
{
    enum { FVF = D3DFVF_XYZRHW | D3DFVF_TEX2 };   // 0x204

    float x;        // +0x00 screen x
    float y;        // +0x04 screen y
    float z;        // +0x08 depth (1.0)
    float rhw;      // +0x0C reciprocal w (0.1)
    float fMaskU;   // +0x10 stage 0: the place in the view / the view width
    float fMaskV;   // +0x14
    float fTileU;   // +0x18 stage 1: the place in the tile / the tile size
    float fTileV;   // +0x1C
};

C_ASSERT(sizeof(SMinimapTileVertex) == 0x20);
C_ASSERT(offsetof(SMinimapTileVertex, fMaskU) == 0x10);
C_ASSERT(offsetof(SMinimapTileVertex, fTileU) == 0x18);
