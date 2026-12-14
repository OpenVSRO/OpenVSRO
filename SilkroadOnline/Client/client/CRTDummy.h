#pragma once

#include <windows.h>
#include "client/CRTSocket.h"   // base (ported)
#include "EngineCommon/MemPool.h"   // CMemPool (g_runtimeDummyPool)

// CRTDummy (RTTI .?AVCRTDummy@@, vftable 0xE0DC58, 7 slots) : public CRTSocket. sizeof 0x98, kind 2.
//
// The non-animated runtime socket of a skeleton render branch: a dummy (attachment point) that carries a
// fixed local transform and only chains it onto its parent's world transform. It never blends or skins,
// so four of the five abstract socket slots are empty here; only UpdateTransformRecursive does work.
// Adds no members over CRTSocket. Allocated only from the per-kind dummy pool (CMemPool<...,CRTDummy,
// 1000,1> @0x11144C0, allocator 0xC51E80 -- see CRTBranch.cpp), never plain-new'd. Source compiland:
// objengine RTSkeleton.cpp. Obj in CRTDummy.cpp.
class CRTDummy : public CRTSocket
{
public:
    // Inlined into the pool allocator 0xC51E80: CRTSocket() runs, then kind is set to 2. The bracket-name
    // byte is NOT cleared (quirk; CRTBone clears it).
    CRTDummy();

    // slot 0 (0xC51E10): the base CRTSocket destructor (virtual) does all teardown; the compiler emits
    // the scalar deleting thunk (free(this) when flags bit0 is set).
    virtual ~CRTDummy();

    // slot 2 (0xC51DC0): no-op -- a dummy never blends.
    virtual void BlendTransform(float weight, const STransform7* pTransform);

    // slot 3 (0xC4BBB0): world transform = parent world transform composed with this dummy's local
    // transform, then recurse into children. The only slot that does work.
    virtual void UpdateTransformRecursive(char bOnlyDirty);

    // slot 4 (0xC51DD0): no-op.
    virtual void ResetBlend(char bOnlyDirty);
    // slot 5 (0xC51DE0): no-op.
    virtual void FlushBlend(char bOnlyDirty);
    // slot 6 (0xC51DF0): no-op -- a dummy's pose matrices stay as set.
    virtual void UpdateTransform();
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(sizeof(CRTDummy) == (sizeof(void*) == 8 ? 184 : 0x98));   // no own members over CRTSocket

// 0x11144C0 ("S00054"): the pool every runtime dummy comes from (New 0xC51E80, Delete 0xC4AFF0).
extern CMemPool<0x5330303035340000ui64, CRTDummy, 1000, 1> g_runtimeDummyPool;
