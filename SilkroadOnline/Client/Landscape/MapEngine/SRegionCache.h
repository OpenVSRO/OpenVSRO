#pragma once

// SRegionCache: one loaded region (6x6 blocks of 320 units): the handle of its height file, its place,
// its light map and texture, its map objects. No vftable, no RTTI of its own; the name is the
// CInstPool's template argument (CInstPool<"MAP002", SRegionCache, 50, 1> at SWorld+0x24BB, cached by
// SWorld::m_regionCache "m_RegionCache"). sizeof 11139: the pool's object size (the item adds the
// 12-byte header, rounded up to 8). Packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// Made by SWorld::LoadRegionCache (0xA361B0, MapCallBack.cpp), released by SWorld::ReleaseRegionCache
// (0xA36BB0). Constructor 0xA35F80 (the texture, the hash map, the 36 cells), ResetForPool 0xA35470.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "BSLib/PoolStl.h"                  // LHashMap
#include "client/CTextureRuntime.h"
#include "SRegionCell.h"

struct SIsBig;

#pragma pack(push, 1)

struct SRegionCache
{
    enum
    {
        kCellsPerSide   = 6,
        kCellCount      = kCellsPerSide * kCellsPerSide,
        kLightMapSide   = 96,               // 20x20-unit light cells
    };

    // 0xA35470 (CInstPool: 1 when the region is handed out, 0 when it goes back; only 1 acts): the
    // state byte cleared and every cell's three object lists emptied.
    void ResetForPool(int bAcquire);

    // 0xA31D20 (the index files it under SBlockCache, but the callers pass the region): unless loaded
    // or loading, the region texture "<z>\<x>.t" of the map pack: its light map read, the texture
    // loaded now (bLoadNow; the callers pass SWorld::m_dwObjectContext) or queued; an empty 512x512
    // DXT1 texture when the file is missing or not version "1001".
    void LoadTerrainTexture(BOOL bLoadNow);
    // 0xA34A90: once per load, the large objects' models (started with the default animation) and
    // world bounds.
    void PrepareRegionObjects();

    HANDLE                  hHeightFile;        // +0x0000 "<z>\<x>.m" of the map pack (SWorld's map file manager)
    BYTE                    byState;            // +0x0004 (ResetForPool 0)
    WORD                    wRegionId;          // +0x0005 x | z << 8
    D3DXVECTOR3             vPosition;          // +0x0007 (x * 1920, 0, z * 1920)
    D3DXVECTOR3             vOffset;            // +0x0013 from the current region (SWorld::GetRegionOffset)
    CTextureRuntime         texture;            // +0x001F
    BYTE                    abLightMap[kLightMapSide * kLightMapSide]; // +0x0073 SWorld::GetRegionLightFactor (/ 384)
    BYTE                    ab2473[2];          // +0x2473
    BYTE                    bEnvironmentGroupEnabled; // +0x2475 the region's RegisterWorldObject group is enabled: its blocks have no water
    BYTE                    bObjectsPrepared;   // +0x2476 PrepareRegionObjects ran
    LHashMap<DWORD, SIsBig*>::Type mapLargeObjects; // +0x2477 the objects whose name is NAME_LARGE, by cache key
    SRegionCell             aCell[kCellCount];  // +0x249F z * 6 + x
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SRegionCache, byState) == (sizeof(void*) == 8 ? 8 : 0x0004));
C_ASSERT(FIELD_OFFSET(SRegionCache, wRegionId) == (sizeof(void*) == 8 ? 9 : 0x0005));
C_ASSERT(FIELD_OFFSET(SRegionCache, vPosition) == (sizeof(void*) == 8 ? 11 : 0x0007));
C_ASSERT(FIELD_OFFSET(SRegionCache, vOffset) == (sizeof(void*) == 8 ? 23 : 0x0013));
C_ASSERT(FIELD_OFFSET(SRegionCache, texture) == (sizeof(void*) == 8 ? 35 : 0x001F));
C_ASSERT(FIELD_OFFSET(SRegionCache, abLightMap) == (sizeof(void*) == 8 ? 163 : 0x0073));
C_ASSERT(FIELD_OFFSET(SRegionCache, ab2473) == (sizeof(void*) == 8 ? 9379 : 0x2473));
C_ASSERT(FIELD_OFFSET(SRegionCache, bEnvironmentGroupEnabled) == (sizeof(void*) == 8 ? 9381 : 0x2475));
C_ASSERT(FIELD_OFFSET(SRegionCache, bObjectsPrepared) == (sizeof(void*) == 8 ? 9382 : 0x2476));
C_ASSERT(FIELD_OFFSET(SRegionCache, mapLargeObjects) == (sizeof(void*) == 8 ? 9383 : 0x2477));
C_ASSERT(FIELD_OFFSET(SRegionCache, aCell) == (sizeof(void*) == 8 ? 9447 : 0x249F));
C_ASSERT(sizeof(SRegionCache) == (sizeof(void*) == 8 ? 12075 : 11139));
