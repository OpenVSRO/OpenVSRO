#pragma once

// SIsBig: one map object instance of a region (the value of SWorld's object cache "m_Object" at
// +0x23DF; a large one is also kept by key in its region). No vftable, no RTTI of its own; the name is
// the CInstPool's template argument (CInstPool<"MAP003", SIsBig, 500, 1> at SWorld+0x2517).
// sizeof 219: the pool's object size (the item adds the 12-byte header, rounded up to 8: 232).
// Packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// Made by SWorld::CreateMapObject (0xA33530): the placement record copied, the name entry linked.
// Constructor 0xA39170 (the bounds empty, +0x33 = 1), ResetForPool 0xA38D20 (taken from the pool:
// no resource, no name, no key, the fade state cleared). The model is loaded once by
// EnsureMapObjectResource (SBlockCache's PrepareObjects / PrepareNearObjects,
// SRegionCache::PrepareRegionObjects), which then start its idle animation (PlayAnimation).

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "BSLib/PoolStl.h"                  // LString
#include "client/SOrientedBox.h"
#include "SMapObjectRecord.h"
#include "SMapObjectFade.h"

struct SModelNameEntry;
class CCompoundObj;

#pragma pack(push, 1)

struct SIsBig
{
    // 0xA39170
    SIsBig();
    // 0xA38D20 (CInstPool: 1 when the instance is handed out, 0 when it goes back; only 1 acts).
    void ResetForPool(int bAcquire);

    // 0xA38F60 (index EnsureMapObjectResource): a named object without a model loads it (SWorld::
    // LoadObjectModel; counted in SWorld::m_nLoadedObjectModels), turns it by fYaw, places it at
    // vPosition (after the origin) and takes the rotated bounds and the radius of its bounds. TRUE when
    // the model was loaded here.
    BOOL EnsureMapObjectResource();
    // 0xA38DA0: the model's animation strName (CCompoundObj::FindOrCreateAnimation, key 1).
    void* FindAnimation(const LString& strName, short nArg);
    // 0xA38DC0 (index PlayAnimation): start the model's animation strName: a new one as the primary
    // animation (the record's state takes nState), an attached one as the secondary.
    void* PlayAnimation(const LString& strName, short nState);
    // (Inline in SBlockCache::UpdateObjectBounds 0xA33670 and SRegionCache::PrepareRegionObjects
    // 0xA34A90.) The world place relative to the current region, the world box and its corners; the
    // model is moved there.
    void UpdateWorldBounds();

    // 0x00EC5934 "default": the animation the objects start when their model is loaded (SBlockCache::
    // PrepareObjects / PrepareNearObjects, SRegionCache::PrepareRegionObjects).
    static const LString s_strDefaultAnimation;

    SMapObjectRecord    record;             // +0x00 the placement (SWorld::CreateMapObject)
    SMapObjectFade      fade;               // +0x1E (ResetForPool: state and alpha 0); fade.dwGeneration: the region shift's generation (SWorld::ShiftBlock)
    DWORD               dwIntersectStamp;   // +0x2B SWorld::IntersectVisibleWorld: its m_dwIntersectStamp when the object was last tested (once per call)
    CCompoundObj*       pResource;          // +0x2F the loaded model (SWorld::LoadObjectModel); released by SWorld::ReleaseMapObject
    DWORD               dw33;               // +0x33 1 (constructor)
    DWORD               dwPlacementKey;     // +0x37 RegisterWorldObject's key; 0 / -1: none (the control binder skips it)
    D3DXVECTOR3         vLocalMin;          // +0x3B the rotated resource bounds
    D3DXVECTOR3         vLocalMax;          // +0x47
    SModelNameEntry*    pName;              // +0x53 the name entry (NULL: none)
    D3DXVECTOR3         vWorldPosition;     // +0x57 the position relative to the current region
    SOrientedBox        worldBox;           // +0x63 vWorldPosition + vLocalMin / vLocalMax and its corners
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SIsBig, fade)               == 0x1E);
C_ASSERT(FIELD_OFFSET(SIsBig, dwIntersectStamp)   == 0x2B);
C_ASSERT(FIELD_OFFSET(SIsBig, pResource)          == 0x2F);
C_ASSERT(FIELD_OFFSET(SIsBig, dw33) == (sizeof(void*) == 8 ? 55 : 0x33));
C_ASSERT(FIELD_OFFSET(SIsBig, dwPlacementKey) == (sizeof(void*) == 8 ? 59 : 0x37));
C_ASSERT(FIELD_OFFSET(SIsBig, vLocalMin) == (sizeof(void*) == 8 ? 63 : 0x3B));
C_ASSERT(FIELD_OFFSET(SIsBig, vLocalMax) == (sizeof(void*) == 8 ? 75 : 0x47));
C_ASSERT(FIELD_OFFSET(SIsBig, pName) == (sizeof(void*) == 8 ? 87 : 0x53));
C_ASSERT(FIELD_OFFSET(SIsBig, vWorldPosition) == (sizeof(void*) == 8 ? 95 : 0x57));
C_ASSERT(FIELD_OFFSET(SIsBig, worldBox) == (sizeof(void*) == 8 ? 107 : 0x63));
C_ASSERT(sizeof(SIsBig) == (sizeof(void*) == 8 ? 227 : 219));
