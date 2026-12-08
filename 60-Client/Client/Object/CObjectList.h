#pragma once

#include <windows.h>                 // C_ASSERT
#include <stddef.h>                  // offsetof
#include "BSLib/PoolStl.h"           // LVector : the client's pooled (allocator_nonthread) std::vector

// CObjectList (RTTI .?AVCObjectList@@ @0xEE3200; class, no bases, no vtable, non-polymorphic).
// It is exactly one checked pointer-vector image, sizeof 0x10:
//   +0x00 _Myproxy   (never initialised by the inlined derived ctors; benign SECURE_SCL aux slot)
//   +0x04 _Myfirst   (begin)
//   +0x08 _Mylast    (end)
//   +0x0C _Myend     (capacity end)
// i.e. an LVector<void*>::Type object. Per the META-RULE we hold the REAL library vector and let the
// compiler re-inline its ctor/dtor instead of hand-rolling the 4-pointer struct + a hand free().
//
// Elements are NON-owned 4-byte pointers; the base never dereferences them, so the element type is
// left generic (void*). Each derived class owns a typed list over the same storage (e.g.
// CRTNavMeshTerrain's SNavMeshInst*). Derived classes embed CObjectList at the BaseClassDescriptor
// mdisp: CRTNavMeshTerrain +0x14, CRTNavCellQuad +0x0C, CNavMeshBuilder / CNavCell +0x04; in every
// case the next member begins exactly 0x10 after the base.
//
// Functions:
//  * 0x402dc0 IS this class's destructor: it deallocates the capacity storage and zeroes the three
//    pointers = ~vector<void*>. It is modelled as the m_items member's (compiler-generated) dtor, NOT
//    a hand free(); see docs/address-map.tsv row 0x402dc0 -> CObjectList::~CObjectList.
//  * The ctor is inlined into each derived ctor (three zero stores at +4/+8/+0xC) = a default-
//    constructed empty vector; no out-of-line ctor function exists.
//  * NOTE on an index mislabel: 0x403940 was wrongly attributed to CObjectList by the "helper"
//    heuristic. It is CRTNavMeshTerrain::GetTileValue (already ported & mapped) -- do NOT re-add it.

class CObjectList
{
public:
    LVector<void*>::Type m_items;    // +0x00  non-owned 4-byte element pointers; dtor frees storage only
};

C_ASSERT(sizeof(CObjectList) == 0x10);
