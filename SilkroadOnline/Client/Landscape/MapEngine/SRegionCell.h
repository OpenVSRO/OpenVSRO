#pragma once

// SRegionCell: one 320x320 cell (= one terrain block) of a region's 6x6 grid (SRegionCache::aCell;
// no RTTI, the name is ours). 49 bytes, packed like SWorld: the objects of the cell from the region's
// object file (SWorld::LoadRegionCache 0xA361B0) in three lists, and the flags of the per-list
// preparation the visible blocks run (SBlockCache's PrepareDungeons / PrepareObjects /
// PrepareNearObjects set bits 2 / 4 / 8; the block loader clears them). Constructor / destructor
// 0xA34350 / 0xA04470 (the eh vector iterators of SRegionCache's constructor).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LVector

struct SMapDungeon;
struct SIsBig;

#pragma pack(push, 1)

struct SRegionCell
{
    enum
    {
        PREPARED_DUNGEONS       = 0x02,
        PREPARED_OBJECTS        = 0x04,
        PREPARED_NEAR_OBJECTS   = 0x08,
    };

    LVector<SMapDungeon*>::Type vecDungeons;        // +0x00 the dungeon cache's values
    LVector<SIsBig*>::Type      vecObjects;         // +0x10 the object cache's values (also RegisterWorldObject's)
    LVector<SIsBig*>::Type      vecNearObjects;     // +0x20 prepared only within 7 blocks
    BYTE                        byPrepared;         // +0x30 PREPARED_*
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SRegionCell, vecObjects) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(FIELD_OFFSET(SRegionCell, vecNearObjects) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(SRegionCell, byPrepared) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(sizeof(SRegionCell) == (sizeof(void*) == 8 ? 73 : 49));
