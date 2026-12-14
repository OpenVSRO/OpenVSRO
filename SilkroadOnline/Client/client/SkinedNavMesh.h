#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LVector : the client's pooled vector
#include "GeoSubBlock.h"     // GeoVec3 (shared vertex record)

// SkinedNavMesh (RTTI owner name "SkinedNavMesh" in the index, non-polymorphic, sizeof 0x30): the
// skinned navigation sub-mesh a CPrimMesh builds lazily at CPrimMesh+0x254 when the ".bms" header
// carries a nav-mesh offset. Three plain vectors (vertices / indices / per-vertex skin weights).
// Pooled through CMemPool<"S00042", SkinedNavMesh, 1000, 1> at 0x1114048.
//   ctor 0xC1AB40 (zero the nine vector words), dtor 0xC16360 (clear + free all three buffers).
//   CreateSkinedNavMesh 0xC1B3C0 = g_skinedNavMeshPool.New(); the dead WriteNavigationMesh 0xC12370
//   (no xrefs) is the only writer and is not ported.

// Per-vertex, two-influence skin record (6 bytes, packed): each influence is a bone-name index into
// CPrimMesh::m_vec28 (0xFF = no influence) plus a 16-bit weight (0xFFFF decodes as 1.0, else w/65535).
// Shared with CPrimMesh::m_vec6b (same stream layout, section 3.2 of the analysis).
#pragma pack(push, 1)
struct MeshSkinWeights2
{
    struct Influence
    {
        BYTE           nameIdx;   // +0x00  index into the bone-name list; 0xFF = none
        unsigned short weight;    // +0x01  packed weight (0xFFFF -> 1.0f, else weight / 65535.0f)
    } inf[2];
};
#pragma pack(pop)
C_ASSERT(sizeof(MeshSkinWeights2) == 6);

class SkinedNavMesh
{
public:
    // 0xC1AB40: zero the nine vector words (all three vectors empty). Pure default member construction.
    SkinedNavMesh();

    // 0xC16360: clear then free all three buffers; pure member teardown in member-reverse order.
    ~SkinedNavMesh();

public:
    LVector<GeoVec3>::Type          m_verts;     // +0x00  nav vertices (stride 12)
    LVector<unsigned short>::Type   m_indices;   // +0x10  nav triangle indices (stride 2)
    LVector<MeshSkinWeights2>::Type m_skin;      // +0x20  per-vertex skin weights (stride 6)
};

C_ASSERT(sizeof(SkinedNavMesh) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(SkinedNavMesh, m_indices) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SkinedNavMesh, m_skin) == (sizeof(void*) == 8 ? 48 : 0x20));
