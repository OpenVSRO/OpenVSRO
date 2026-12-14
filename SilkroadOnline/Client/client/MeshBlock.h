#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LVector : the client's pooled vector

class CPrim;
class CPrimMesh;

// MeshBlock (RTTI "MeshBlock", vftable 0x00E0C7CC, 1 slot = the virtual scalar-deleting destructor,
// sizeof 0x40): the runtime vertex/index/skin buffers a CPrimMesh builds for a weighted (skinned) mesh,
// embedded at CPrimMesh+0x204. CPrimMesh::BindSkeleton drives it: BuildVerticesAndIndices fills the
// vertex + index buffers (m_state = 1), BuildTwoInfluenceSkinWeights then resolves per-vertex bone
// influences against the bound skeleton (m_state = 2). Clear() empties the three buffers (capacity kept).
//   ctor 0xC1ABF0, virtual dtor 0xC16890 (scalar-deleting thunk 0xC16920), Clear 0xC166E0,
//   BuildVerticesAndIndices 0xC1B040, BuildTwoInfluenceSkinWeights 0xC1B1C0.

// One runtime render vertex (32 bytes = the first 32 bytes of the source 44-byte mesh vertex: the
// builder copies position / normal / uv straight across).
struct MeshBlockVertex
{
    float pos[3];      // +0x00
    float normal[3];   // +0x0C
    float uv[2];       // +0x18
};
C_ASSERT(sizeof(MeshBlockVertex) == 32);

// One two-influence skin record (8 bytes).
struct MeshBlockSkin
{
    signed char    bone[2];   // +0x00  skeleton bone index per influence; -1 (0xFF) = none
    unsigned short pad;       // +0x02  stays 0 (resize fill = 8 zero bytes)
    float          weight0;   // +0x04  w0 / (w0 + w1), 0.0f when no influence; weight1 = 1 - weight0 implied
};
C_ASSERT(sizeof(MeshBlockSkin) == 8);

class MeshBlock
{
public:
    // 0xC1ABF0: install the vftable, zero the three scalars, leave the three vectors empty.
    MeshBlock();

    // 0xC16890 (vtable slot 0; scalar-deleting thunk 0xC16920): Clear(), then the three vector buffers
    // free in reverse order (implicit member dtors).
    virtual ~MeshBlock();

    // 0xC166E0: zero the three scalars and empty the three buffers (capacity retained). NOT a free.
    void Clear();

    // 0xC1B040 (index name BuildSimpleSkinVerticesAndIndices_C1B040): size the vertex buffer to the
    // source vertex count, copy position/normal/uv from the source's non-skinned vertex list, then
    // flatten the triangle list into the 16-bit index buffer. Reads m_vec44 / m_vec6a of the source.
    void BuildVerticesAndIndices(const CPrimMesh& geom);

    // 0xC1B1C0 (index name BuildTwoInfluenceSkinWeights_C1B1C0): resize the skin buffer to the vertex
    // count, then per vertex decode up to two bone influences (bone name -> skeleton bone index, packed
    // weight -> float), normalising weight0 = w0 / (w0 + w1). Sets m_state = 2.
    void BuildTwoInfluenceSkinWeights(const CPrimMesh& geom, CPrim* skeleton);

public:
    // +0x00 vftable
    int                              m_state;     // +0x04  0 empty, 1 verts+indices built, 2 skin built
    int                              m_field08;   // +0x08  ctor 0 (never written in this range)
    int                              m_field0C;   // +0x0C  ctor 0 (never written in this range)
    LVector<MeshBlockVertex>::Type   m_verts;     // +0x10  render vertices (stride 32)
    LVector<unsigned short>::Type    m_indices;   // +0x20  triangle indices (stride 2)
    LVector<MeshBlockSkin>::Type     m_skin;      // +0x30  per-vertex skin weights (stride 8)
};

C_ASSERT(sizeof(MeshBlock) == (sizeof(void*) == 8 ? 96 : 0x40));
C_ASSERT(offsetof(MeshBlock, m_state) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(MeshBlock, m_verts) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(MeshBlock, m_indices) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(MeshBlock, m_skin) == (sizeof(void*) == 8 ? 72 : 0x30));
