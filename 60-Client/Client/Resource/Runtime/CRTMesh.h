#pragma once

#include <windows.h>
#include <stddef.h>
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolRTMesh)

// CRTMesh (RTTI .?AVCRTMesh@@, primary vftable 0xE0D848 with two slots). Root class, no base, size
// 0x20. It borrows a primitive resource and owns two raw buffers sized from that primitive's vertex
// count (there is no embedded STL container or pool in CRTMesh itself). CRTMeshDynamic derives from it.
//
// Wave status: the lifecycle (constructor 0xC336F0, virtual destructor 0xC33720, Initialize slot 1
// 0xC34DA0) is ported here. Slot 0 of the two-slot vftable is the VIRTUAL DESTRUCTOR: the entry points at
// CRTMesh's compiler-generated scalar-deleting thunk (0xC34D80), which runs the destructor body 0xC33720
// and optionally frees the object. Modelling it as a virtual dtor (rather than a bogus non-destructor
// "VFunc0") lets derived scalar-deleting-dtor overrides such as CRTMeshDynamic bind at slot 0.
// The skinned-mesh hit members (MapSkinnedTrianglePoint 0xC3AFA0, SkinNavigationVertices 0xC3B320,
// FindSkinnedNavigationTriangle 0xC3B630) are dead in the original: their only callers are the forwarders
// 0xC3B9F0 / 0xC3BA10, reached only from the unreferenced fragments 0xC2BE80 / 0xC2BEF0. They and the dead
// body 0xC36D40 are not ported.

class CPrimMesh;   // the borrowed mesh primitive (CPrimMesh.h)
struct SCompoundBounds;   // CCompoundObj.h
struct SCompoundMatrix;   // CCompoundObj.h

class CRTMesh
{
public:
    CRTMesh();                                   // 0x0C336F0
    virtual ~CRTMesh();                          // vftable slot 0 (dtor body 0x0C33720; scalar-deleting thunk 0x0C34D80)
    virtual int Initialize(CPrimMesh* primitive);       // vftable slot 1 (0x0C34DA0)

    // 0xC33760: the mesh state (m_field10; CRTGeometry::ApplyMeshState / SetMeshState).
    int SetState(int nState) { m_field10 = nState; return nState; }

    // 0x0C362C0: grow *pBounds by the primitive's vertices rotated / scaled by *pMatrix (no translation).
    void TransformVerticesIntoBounds(SCompoundBounds* pBounds, const SCompoundMatrix* pMatrix);

    // vptr occupies +0x00.
    CPrimMesh*      m_primitive;   // +0x04 - borrowed; not released by the destructor
    int             m_field08;     // +0x08
    int             m_field0C;     // +0x0C
    int             m_field10;     // +0x10 - constructed to 1
    void*           m_bufferA;     // +0x14 - owned, new[8 * vertexCount]
    void*           m_bufferB;     // +0x18 - owned, new[12 * vertexCount]
    unsigned char   m_flag1C;      // +0x1C
    unsigned char   gap_1D[3];     // +0x1D
};

C_ASSERT(offsetof(CRTMesh, m_primitive) == 0x04);
C_ASSERT(offsetof(CRTMesh, m_field10)   == 0x10);
C_ASSERT(offsetof(CRTMesh, m_bufferA)   == 0x14);
C_ASSERT(offsetof(CRTMesh, m_bufferB)   == 0x18);
C_ASSERT(offsetof(CRTMesh, m_flag1C)    == 0x1C);
C_ASSERT(sizeof(CRTMesh) == 0x20);

// 0x01114260: the CRTMesh pool ("S00046"; static initialiser 0xD7A460).
extern CMemPool<0x5330303034360000ui64, CRTMesh, 1000, 1> g_poolRTMesh;
