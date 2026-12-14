#pragma once

// SMapDungeon: one dungeon placed on the outdoor map (the value of SWorld's dungeon cache "m_Dungeon"
// at +0x240B; no vftable, no RTTI, the name is ours). 223 bytes, packed like SWorld, plain heap:
// SWorld::CreateMapDungeon (0xA335B0) makes it with operator new(0xDF) and the constructor 0xA390D0
// (both bounds empty), clears the two links (0xA38E40), copies the placement record and links the
// name entry; SWorld::ReleaseMapDungeon (0xA306C0) deletes the dungeon object and frees it.
// EnsureResource (0xA39240; SBlockCache::PrepareDungeons) acquires the dungeon object of the name from
// the resource manager and finds its block.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "client/SOrientedBox.h"
#include "SMapObjectRecord.h"
#include "SMapObjectFade.h"

class IDungeonObj;
class CRTDunBlock;
struct SModelNameEntry;

#pragma pack(push, 1)

struct SMapDungeon
{
    // 0xA390D0 (InitBoundsMinMax): both boxes empty (min +1e38, max -1e38); nothing else is set.
    SMapDungeon();
    // 0xA38E40: no dungeon object, no block.
    void ClearLinks();
    // 0xA39240: a dungeon without its object acquires it by the name (resource manager slot 3), finds
    // its block by the block name SWorld::m_mapObjExtInfo keeps for the placement (object id |
    // wRegion << 16), prepares the block and takes the radius of its bounds. TRUE when the block was
    // found here.
    BOOL EnsureResource(WORD wRegion);

    SMapObjectRecord    record;         // +0x00 the placement (SWorld::CreateMapDungeon)
    SMapObjectFade      fade;           // +0x1E
    BYTE                ab2B[4];        // +0x2B
    DWORD               dwDrawGeneration; // +0x2F SWorld::RenderVisibleObjects: the m_nTextureLodGeneration it was last drawn in
    BYTE                ab33[4];        // +0x33
    IDungeonObj*        pDungeonObj;    // +0x37 from the resource manager (AcquireDungeonObject)
    CRTDunBlock*        pBlock;         // +0x3B the dungeon's block of the placement
    SModelNameEntry*    pName;          // +0x3F the name entry
    D3DXVECTOR3         vMin;           // +0x43
    D3DXVECTOR3         vMax;           // +0x4F
    D3DXVECTOR3         vWorldPosition; // +0x5B the position relative to the current region (SBlockCache::UpdateObjectBounds)
    SOrientedBox        worldBox;       // +0x67 vWorldPosition + vMin / vMax and its corners
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SMapDungeon, fade)        == 0x1E);
C_ASSERT(FIELD_OFFSET(SMapDungeon, ab2B)        == 0x2B);
C_ASSERT(FIELD_OFFSET(SMapDungeon, dwDrawGeneration) == 0x2F);
C_ASSERT(FIELD_OFFSET(SMapDungeon, ab33)        == 0x33);
C_ASSERT(FIELD_OFFSET(SMapDungeon, pDungeonObj) == 0x37);
C_ASSERT(FIELD_OFFSET(SMapDungeon, pBlock) == (sizeof(void*) == 8 ? 63 : 0x3B));
C_ASSERT(FIELD_OFFSET(SMapDungeon, pName) == (sizeof(void*) == 8 ? 71 : 0x3F));
C_ASSERT(FIELD_OFFSET(SMapDungeon, vMin) == (sizeof(void*) == 8 ? 79 : 0x43));
C_ASSERT(FIELD_OFFSET(SMapDungeon, vMax) == (sizeof(void*) == 8 ? 91 : 0x4F));
C_ASSERT(FIELD_OFFSET(SMapDungeon, vWorldPosition) == (sizeof(void*) == 8 ? 103 : 0x5B));
C_ASSERT(FIELD_OFFSET(SMapDungeon, worldBox) == (sizeof(void*) == 8 ? 115 : 0x67));
C_ASSERT(sizeof(SMapDungeon) == (sizeof(void*) == 8 ? 235 : 0xDF));
