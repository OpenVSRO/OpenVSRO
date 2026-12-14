#pragma once

// SBlockCache: one terrain block (320x320 units, one cell of a region): its height-file data, its
// terrain layers, bounds and place, the links to its region and cell. No vftable, no RTTI of its own;
// the name is the CInstPool's template argument (CInstPool<"MAP001", SBlockCache, 500, 1> at
// SWorld+0x245F, cached by SWorld::m_blockCache "m_BlockCache"). sizeof 3300: the pool's object size
// (the item adds the 12-byte header, rounded up to 8: 3312). Packed like SWorld (Map.cpp builds under
// #pragma pack(1)).
//
// Made by SWorld::CreateBlockCache (0xA35C50), released by SWorld::ReleaseBlockCache (0xA35390).
// Constructor 0xA344C0, ResetForPool 0xA033D0; the terrain layers, the vertex buffer, the height plane
// and the water alpha are F4's.

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "BSLib/PoolStl.h"   // LVector
#include "SBlockMapData.h"
#include "SBlockDetailEntry.h"
#include "STerrainHeightPlane.h"

class IVBStatic;

struct SLOD;
struct SRegionCache;
struct SRegionCell;

#pragma pack(push, 1)

struct SBlockCache
{
    enum
    {
        kLayerCount     = 4,
        kBlockSize      = 320,      // units per block side
    };

    // 0xA344C0 (index ResetBoundsState): no layers, the bounds empty (min +1e38, max -1e38).
    SBlockCache();
    // 0xA033D0 (index ResetBlockLayerTextures; CInstPool: 1 when the block is handed out, 0 when it
    // goes back): handed out, the layers, the vertex buffer and the layer state are cleared; given
    // back, every layer goes back to SWorld's SLOD pool (its index buffer to the resource manager).
    void ResetForPool(int bAcquire);

    // 0xA232A0: layer nLayer's tile texture references dropped (a tile texture no layer uses any more is
    // released), its alpha atlas and index buffer released, the layer back to SWorld's SLOD pool.
    void ReleaseTerrainLayer(int nLayer);
    // 0x9FB500 (index FitBlockTerrainHeightPlanes; with SWorld::m_bTerrainEnabled): the static vertex
    // buffer of the 17x17 grid made and filled (positions and normals, in s_awGridVertexRemap order),
    // the height plane fitted to the vertices.
    void FitTerrainHeightPlanes();
    // 0xA27880 (with SWorld::m_bTerrainEnabled): terrain layer nLayer (every (1 << nLayer)-th vertex)
    // made again: layer 0 first scatters the detail objects (vecDetail); the layer's tiles (sorted,
    // at most SLOD::kMaxTiles; each tile texture referenced and loaded on first use), its alpha atlas
    // and its index buffer of the tiles' triangle batches.
    void BuildTerrainLayer(int nLayer);
    // 0x9FB280 (index BuildBlockAlphaTexture): for water of type 0, the water depth at each vertex
    // (abWaterDepth, 0 .. 15), mapData.byWaterFlag from it and a 17x17 alpha texture of the depths;
    // then the water edge codes. Sets bAlphaBuilt.
    void BuildAlphaTexture();
    // 0x9F6550 (index BuildTileEdgeCodes): per tile cell, the shore code (abWaterEdge, 0 .. 8) from
    // which of its neighbour vertices are dry.
    void BuildWaterEdgeCodes();
    // 0xA34200 / 0xA34140 / 0xA342B0: once per cell load (SRegionCell::PREPARED_*), the resources of
    // the cell's dungeons / objects / near objects (an object whose model loads here gets the record
    // state 0xFFFF and starts its animation; a placed one is bound to its control first), then their
    // world bounds.
    void PrepareDungeons();
    void PrepareObjects();
    void PrepareNearObjects();
    // 0xA33670 (771 bytes; index UpdateObjectBoundsByMask): the world places and bounds of the cell's
    // dungeons / objects / near objects (byMask 2 / 4 / 8); their dungeon blocks and models are moved
    // there.
    void UpdateObjectBounds(BYTE byMask);

    // The world box as the six floats IFrustum::IntersectsAxisAlignedBox takes (vWorldMin, vWorldMax).
    const float* GetWorldAabb() const { return &vWorldMin.x; }

    SBlockMapData           mapData;            // +0x000 read raw from the region's height file
    SLOD*                   apLayer[kLayerCount]; // +0xA0F the terrain layers (SWorld::m_lodObjectPool)
    IVBStatic*              pVertexBuffer;      // +0xA1F a static vertex buffer of the resource manager (24-byte vertices, 17x17)
    BYTE                    byLayer;            // +0xA23 the current layer (index in apLayer; SWorld::CollectVisibleWorldBlocks by distance)
    BYTE                    byPrevLayer;        // +0xA24 the layer of the last visibility pass
    BYTE                    abEdgeLayer[4];     // +0xA25 per side (x-1, z+1, x+1, z-1) the layer the edge vertices were stitched for (ResetForPool 0)
    BYTE                    abWaterDepth[17 * 17]; // +0xA29 BuildAlphaTexture: half the water depth at each vertex, 0 .. 15
    BYTE                    abB4A[4];           // +0xB4A
    D3DXVECTOR3             vLocalMin;          // +0xB4E (0, fHeightMin, 0)
    D3DXVECTOR3             vLocalMax;          // +0xB5A (320, max(fHeightMax, water), 320)
    D3DXVECTOR3             vWorldMin;          // +0xB66 vPosition + vLocalMin
    D3DXVECTOR3             vWorldMax;          // +0xB72 vPosition + vLocalMax
    DWORD                   dwKey;              // +0xB7E the cache key: block x << 8 | block z << 20
    DWORD                   dwCellKey;          // +0xB82 the same layout for the cell in the region (x % 6, z % 6)
    D3DXVECTOR3             vPosition;          // +0xB86 the corner, relative to the current region
    STerrainHeightPlane     heightPlane;        // +0xB92 FitTerrainHeightPlanes
    BYTE                    bHorizonTested;     // +0xBA2 SWorld::CollectVisibleWorldBlocks: the horizon quads were drawn
    BYTE                    byBA3;              // +0xBA3
    BYTE                    bAlphaBuilt;        // +0xBA4 BuildAlphaTexture ran
    WORD                    wRegionId;          // +0xBA5 the region (a reference in SWorld::m_regionCache)
    SRegionCache*           pRegion;            // +0xBA7
    LVector<SBlockDetailEntry>::Type vecDetail; // +0xBAB (F4 / F5)
    SRegionCell*            pCell;              // +0xBBB pRegion's cell of the block
    IDirect3DTexture9*      pAlphaTexture;      // +0xBBF BuildAlphaTexture: the water depths as alpha (17x17)
    BYTE                    abWaterEdge[17 * 17]; // +0xBC3 BuildWaterEdgeCodes: per tile cell (16 x 16 of a 17-wide grid)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockCache, apLayer)       == 0xA0F);
C_ASSERT(FIELD_OFFSET(SBlockCache, pVertexBuffer) == (sizeof(void*) == 8 ? 2607 : 0xA1F));
C_ASSERT(FIELD_OFFSET(SBlockCache, byLayer) == (sizeof(void*) == 8 ? 2615 : 0xA23));
C_ASSERT(FIELD_OFFSET(SBlockCache, byPrevLayer) == (sizeof(void*) == 8 ? 2616 : 0xA24));
C_ASSERT(FIELD_OFFSET(SBlockCache, abEdgeLayer) == (sizeof(void*) == 8 ? 2617 : 0xA25));
C_ASSERT(FIELD_OFFSET(SBlockCache, abWaterDepth) == (sizeof(void*) == 8 ? 2621 : 0xA29));
C_ASSERT(FIELD_OFFSET(SBlockCache, abB4A) == (sizeof(void*) == 8 ? 2910 : 0xB4A));
C_ASSERT(FIELD_OFFSET(SBlockCache, vLocalMin) == (sizeof(void*) == 8 ? 2914 : 0xB4E));
C_ASSERT(FIELD_OFFSET(SBlockCache, vLocalMax) == (sizeof(void*) == 8 ? 2926 : 0xB5A));
C_ASSERT(FIELD_OFFSET(SBlockCache, vWorldMin) == (sizeof(void*) == 8 ? 2938 : 0xB66));
C_ASSERT(FIELD_OFFSET(SBlockCache, vWorldMax) == (sizeof(void*) == 8 ? 2950 : 0xB72));
C_ASSERT(FIELD_OFFSET(SBlockCache, dwKey) == (sizeof(void*) == 8 ? 2962 : 0xB7E));
C_ASSERT(FIELD_OFFSET(SBlockCache, dwCellKey) == (sizeof(void*) == 8 ? 2966 : 0xB82));
C_ASSERT(FIELD_OFFSET(SBlockCache, vPosition) == (sizeof(void*) == 8 ? 2970 : 0xB86));
C_ASSERT(FIELD_OFFSET(SBlockCache, heightPlane) == (sizeof(void*) == 8 ? 2982 : 0xB92));
C_ASSERT(FIELD_OFFSET(SBlockCache, bHorizonTested) == (sizeof(void*) == 8 ? 2998 : 0xBA2));
C_ASSERT(FIELD_OFFSET(SBlockCache, bAlphaBuilt) == (sizeof(void*) == 8 ? 3000 : 0xBA4));
C_ASSERT(FIELD_OFFSET(SBlockCache, wRegionId) == (sizeof(void*) == 8 ? 3001 : 0xBA5));
C_ASSERT(FIELD_OFFSET(SBlockCache, pRegion) == (sizeof(void*) == 8 ? 3003 : 0xBA7));
C_ASSERT(FIELD_OFFSET(SBlockCache, vecDetail) == (sizeof(void*) == 8 ? 3011 : 0xBAB));
C_ASSERT(FIELD_OFFSET(SBlockCache, pCell) == (sizeof(void*) == 8 ? 3035 : 0xBBB));
C_ASSERT(FIELD_OFFSET(SBlockCache, pAlphaTexture) == (sizeof(void*) == 8 ? 3043 : 0xBBF));
C_ASSERT(FIELD_OFFSET(SBlockCache, abWaterEdge) == (sizeof(void*) == 8 ? 3051 : 0xBC3));
C_ASSERT(sizeof(SBlockCache) == (sizeof(void*) == 8 ? 3340 : 3300));
