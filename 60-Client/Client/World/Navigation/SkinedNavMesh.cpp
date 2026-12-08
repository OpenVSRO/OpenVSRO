#include "SkinedNavMesh.h"

// SkinedNavMesh is a plain pooled value type (no vftable). The ctor zeroes the three vector proxies and
// the dtor frees their buffers; both reduce to the compiler-emitted default member construct / destroy,
// so the bodies carry no extra logic. They are kept out of line so the pool's New()/Delete() in
// CPrimMesh.cpp bind them as the real symbols (ctor 0xC1AB40, dtor 0xC16360).

// 0xC1AB40
SkinedNavMesh::SkinedNavMesh()
{
    // m_verts / m_indices / m_skin default-construct empty.
}

// 0xC16360
SkinedNavMesh::~SkinedNavMesh()
{
    // m_skin, m_indices, m_verts free their buffers in member-reverse order (implicit).
}
