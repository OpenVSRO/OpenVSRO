#pragma once

// SBlockGridVertex: one vertex of a terrain block's static vertex buffer (SBlockCache::pVertexBuffer; no
// RTTI, the name is ours). D3DFVF_XYZ | D3DFVF_NORMAL, 24 bytes; the 289 vertices of the 17x17 grid in
// the drawing order of s_awGridVertexRemap (the border first). SBlockCache::FitTerrainHeightPlanes
// (0x9FB500) fills the buffer, SWorld::CollectVisibleWorldBlocks (0xA2B370) rewrites the heights of the
// edges it stitches to the neighbours' layers.

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>   // D3DXVECTOR3

struct SBlockGridVertex
{
    enum { FVF = D3DFVF_XYZ | D3DFVF_NORMAL };

    D3DXVECTOR3 vPosition;      // +0x00 relative to the block's corner
    D3DXVECTOR3 vNormal;        // +0x0C g_avTerrainNormal[SMapVertex::byNormal]
};

C_ASSERT(FIELD_OFFSET(SBlockGridVertex, vNormal) == 0x0C);
C_ASSERT(sizeof(SBlockGridVertex) == 24);

// 0x01109658: x (and z) of the grid's 17 columns (rows): i * 20 (BuildGeodesicDirectionTable 0xA38270,
// the SWorld constructor; defined in SWorld.cpp).
extern float g_afBlockGridCoord[17];
// 0x011096A0: the vertex normals SMapVertex::byNormal indexes (a geodesic sphere of up to 256 directions;
// BuildGeodesicDirectionTable).
extern D3DXVECTOR3 g_avTerrainNormal[256];
