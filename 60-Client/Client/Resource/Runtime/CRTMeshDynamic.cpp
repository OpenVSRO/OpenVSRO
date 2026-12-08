#include "CRTMeshDynamic.h"
#include <algorithm>

// 0x011142B8 "S00047" (static initialiser 0xD7A4A0).
CMemPool<0x5330303034370000ui64, CRTMeshDynamic, 1000, 1> g_poolRTMeshDynamic;

// CRTMeshDynamic : public CRTMesh. Adds a pooled std::vector of 24-byte dynamic-vertex records and keeps
// it in sync with the bound primitive. The vector's construction/teardown/resize/copy are the compiler's
// inlined std::vector operations (the originals call the shared out-of-line pool-vector helpers 0xC19E60
// resize, 0xC80420 assign-copy, 0xC12B50 erase-range, 0xC10300 element copy, 0x402AE0 deallocate); the
// real LVector<CPrimMesh::Elem24>::Type member regenerates them, so none is hand-reconstructed here.

// 0x0C80590: the base CRTMesh ctor runs first (installing the vptr and seeding the base members); the
// m_dynVertices member then default-constructs empty; finally the derived ctor re-flags base m_flag1C to 1.
CRTMeshDynamic::CRTMeshDynamic()
{
    m_flag1C = 1;
}

// 0x0C804F0 (dtor body; slot-0 scalar-deleting thunk 0x0C80570). m_dynVertices clears and frees its storage
// here (compiler-generated member destruction), then ~CRTMesh runs and frees the base's owned buffers.
CRTMeshDynamic::~CRTMeshDynamic()
{
}

// 0x0C80690 (vftable slot 1): bind the primitive through the base, then refresh the dynamic-vertex copy.
// Returns 1 on success, 0 when no primitive was supplied (base Initialize returned 0).
int CRTMeshDynamic::Initialize(CPrimMesh* primitive)
{
    if ( !CRTMesh::Initialize(primitive) )
        return 0;

    RefreshDynamicVertices();
    return 1;
}

// 0x0C805F0: resize m_dynVertices to the primitive's current dynamic-vertex count and copy those records
// out of the primitive's per-vertex records (CPrimMesh::m_vec24, +0x244).
void CRTMeshDynamic::RefreshDynamicVertices()
{
    const LVector<CPrimMesh::Elem24>::Type& source = m_primitive->m_vec24;

    m_dynVertices.resize(source.size());
    std::copy(source.begin(), source.end(), m_dynVertices.begin());
}
