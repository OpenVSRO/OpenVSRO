#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>     // D3DXPLANE, D3DXVECTOR3, D3DXMATRIX
#include "IFrustum.h"
#include "SOrientedBox.h"
#include "EngineCommon/AllocPoolAlign16.h"   // CAllocPoolAlign16

// One lazily-allocated debug-draw vertex (position + packed color; stride 16). Only touched by the
// dead RenderDebugGeometry path and copied by CopyFrom; its data is otherwise unused.
struct SDebugVertex
{
    float x;      // +0x00
    float y;      // +0x04
    float z;      // +0x08
    DWORD color;  // +0x0C
};
C_ASSERT(sizeof(SDebugVertex) == 0x10);

// CFrustum (RTTI .?AVCFrustum@@, vftable 0xE0AC9C, 11 slots). Concrete IFrustum: six normalized
// clip planes and eight world-space corners derived from a view*projection matrix. Slots 0..9 override
// IFrustum; slot 10 (CopyFrom) is a new CFrustum-only virtual. sizeof 0xCC. Created/destroyed through
// CResourceMgr::CreateFrustum / DestroyFrustum. Source: objengine (SimpleViewer).
class CFrustum : public IFrustum
{
public:
    // 0xBC0750: allocate the pooled view-projection matrix, null the debug buffer. Re-initializes the
    // shared NDC-corner table and debug material each construction (idempotent).
    CFrustum();
    // slot 0: 0xBC09C0 destructor body (frees the debug buffer and returns the matrix to the pool). The
    // scalar deleting thunk 0xBC0A50 is compiler-emitted.
    virtual ~CFrustum();

    virtual bool UpdateFromMatrices(const D3DXMATRIX* pProj, const D3DXMATRIX* pView, float fFarOverride);  // slot 1 0xBBF050
    virtual bool ContainsPoint(const D3DXVECTOR3* pt);                                      // slot 2 0xBBF780
    virtual bool IntersectsCube(const D3DXVECTOR3* center, float halfExtent);               // slot 3 0xBBF7E0
    virtual bool IntersectsCenteredBox(const D3DXVECTOR3* center, const D3DXVECTOR3* halfExtents); // slot 4 0xBBFAB0
    virtual bool IntersectsAxisAlignedBox(const float aabb[6]);                             // slot 5 0xBBFDD0
    virtual bool IntersectsAxisAlignedBoxExact(const float aabb[6]);                        // slot 6 0xBC01B0
    virtual bool IntersectsSphere(const D3DXVECTOR3* center, float radius);                 // slot 7 0xBBFD70
    virtual bool IntersectsOrientedBox(const SOrientedBox* box);                            // slot 8 0xBC0030
    virtual void Update(const CFrustum* src, BOOL copyDebug);                               // slot 9 0xBBEEB0 (forwarder)

    // slot 10: 0xBBF560 copy planes/corners/matrix (and, when asked, the debug mesh) from another.
    virtual void CopyFrom(const CFrustum* src, BOOL copyDebug);

public:
    D3DXPLANE     m_planes[6];    // +0x04 normalized clip planes (inside = dot(plane, pt) >= 0)
    D3DXVECTOR3   m_corners[8];   // +0x64 world-space frustum corners (NDC cube through inverse(view*proj))
    D3DXMATRIX*   m_pViewProj;    // +0xC4 pooled 64-byte view*projection matrix (freed in dtor)
    SDebugVertex* m_pDebugVerts;  // +0xC8 lazily allocated 36-vertex debug mesh (NULL after ctor)
};

C_ASSERT(offsetof(CFrustum, m_planes) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CFrustum, m_corners) == (sizeof(void*) == 8 ? 104 : 0x64));
C_ASSERT(offsetof(CFrustum, m_pViewProj) == (sizeof(void*) == 8 ? 200 : 0xC4));
C_ASSERT(offsetof(CFrustum, m_pDebugVerts) == (sizeof(void*) == 8 ? 208 : 0xC8));
C_ASSERT(sizeof(CFrustum) == (sizeof(void*) == 8 ? 216 : 0xCC));

// 0x1112F10 ("S00078", defined in CFrustum.cpp): the shared 64-byte 16-aligned matrix pool (the frustum
// view-projection, CGlobalObj's view / view-projection, CCompoundObj's transform, the socket and
// visibility-checker world matrices).
extern CAllocPoolAlign16<0x5330303037380000ULL, 64, 1000, 1> g_matrixPool64_1112F10;
