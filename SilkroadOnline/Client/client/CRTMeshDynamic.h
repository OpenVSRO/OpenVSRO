#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LVector over the pooled allocator
#include "CRTMesh.h"         // base: CRTMesh (ported, sizeof 0x20)
#include "CPrimMesh.h"       // the primitive's per-vertex records (CPrimMesh::Elem24, m_vec24 +0x244)

// CRTMeshDynamic (RTTI .?AVCRTMeshDynamic@@; vftable 0xE0E6AC) : public CRTMesh.
//
// A runtime mesh that keeps its own editable copy of the primitive's dynamic (morph/soft-body) vertices.
// On top of CRTMesh it owns one pooled std::vector of 24-byte dynamic-vertex records. sizeof 0x30.
//   +0x00..+0x1F  CRTMesh base
//   +0x20  m_dynVertices  (pooled std::vector<CPrimMesh::Elem24>: proxy +0x20, first +0x24, last +0x28, end +0x2C)
//   base m_flag1C (+0x1C) is re-set to 1 by the derived ctor.
//
// Vftable: slot 0 is the virtual destructor (scalar-deleting thunk 0xC80570 -> dtor body 0xC804F0),
// slot 1 overrides CRTMesh::Initialize (0xC80690). The base CRTMesh now models slot 0 as a virtual
// destructor, so these overrides bind correctly.

class CRTMeshDynamic : public CRTMesh
{
public:
    CRTMeshDynamic();                                           // 0x0C80590
    virtual ~CRTMeshDynamic();                                  // slot 0 (dtor body 0x0C804F0; scalar-del thunk 0x0C80570)
    virtual int Initialize(CPrimMesh* primitive);               // slot 1 (0x0C80690) - overrides CRTMesh::Initialize

    void RefreshDynamicVertices();                              // 0x0C805F0

    // CRTMesh base occupies +0x00..+0x1F.
    LVector<CPrimMesh::Elem24>::Type m_dynVertices;   // +0x20 - editable copy of the primitive's m_vec24 records
};

C_ASSERT(offsetof(CRTMeshDynamic, m_dynVertices) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(sizeof(CRTMeshDynamic) == (sizeof(void*) == 8 ? 80 : 0x30));

// 0x011142B8: the CRTMeshDynamic pool ("S00047"; static initialiser 0xD7A4A0).
extern CMemPool<0x5330303034370000ui64, CRTMeshDynamic, 1000, 1> g_poolRTMeshDynamic;
