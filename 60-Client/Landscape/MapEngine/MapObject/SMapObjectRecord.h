#pragma once

// SMapObjectRecord: the placement of one map object (no RTTI, the name is ours). 30 bytes, packed like
// SWorld: the record of a region's object file "<z>\<x>.o2" (SWorld::LoadRegionCache 0xA361B0 reads
// them with one 30-byte read each), the head of SEnvironmentObjectEntry (the objects of
// RegisterWorldObject) and the head of the instances made from them (SIsBig, SMapDungeon copy it).
//
// The object id: bits 0..9 a serial number in the cell, bits 10..12 / 13..15 the 320-unit cell (x / z)
// of the position in its 6x6-cell region. The cache key of the instance is
// wObjectId | wRegionId << 16.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SMapObjectRecord
{
    enum
    {
        FLAG_SKIP   = 0x01,     // byFlags: the record holds no object (the loader drops its slot)
        NAME_LARGE  = 0x01,     // byNameFlags: a large object (the region keeps it by key)
    };
    static const DWORD NO_NAME = 0x80000000;    // dwNameIndex

    // The key of the instance in SWorld's object / dungeon cache.
    DWORD GetCacheKey() const
    {
        return wObjectId | ((DWORD)wRegionId << 16);
    }

    // 0xA38EA0 (index ComputeRelativePosition; SBlockCache::UpdateObjectBounds,
    // SRegionCache::PrepareRegionObjects): the position relative to the current region: vPosition less
    // SWorld::GetOffsetFromCurrentRegion(wRegion).
    void ComputeRelativePosition(D3DXVECTOR3* pOut, WORD wRegion) const;

    DWORD       dwNameIndex;    // +0x00 index in SWorld::m_vecModelNames (bit 31: no name)
    D3DXVECTOR3 vPosition;      // +0x04 in the region
    WORD        wState;         // +0x10 0xFFFF once the object's resource is made
    float       fYaw;           // +0x12 rotation about Y
    WORD        wObjectId;      // +0x16 serial | cell x << 10 | cell z << 13
    WORD        w18;            // +0x18
    BYTE        byNameFlags;    // +0x1A the name entry's flags (copied when the instance is made)
    BYTE        byFlags;        // +0x1B
    WORD        wRegionId;      // +0x1C
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SMapObjectRecord, vPosition)   == 0x04);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, wState)      == 0x10);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, fYaw)        == 0x12);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, wObjectId)   == 0x16);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, w18)         == 0x18);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, byNameFlags) == 0x1A);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, byFlags)     == 0x1B);
C_ASSERT(FIELD_OFFSET(SMapObjectRecord, wRegionId)   == 0x1C);
C_ASSERT(sizeof(SMapObjectRecord) == 30);
