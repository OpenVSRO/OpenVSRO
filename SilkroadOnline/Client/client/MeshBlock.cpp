#include "MeshBlock.h"
#include "CPrimMesh.h"   // the source geometry (m_vec44 / m_vec6a / m_vec6b / m_vec28, VertexCount)
#include "CPrim.h"       // the bound skeleton's base type
#include "CPrimBranch.h" // the bound skeleton (FindChildIndexByName)

// 0xC1ABF0
MeshBlock::MeshBlock()
{
    // vftable installed by the compiler; the three vectors default-construct empty.
    m_state   = 0;
    m_field08 = 0;
    m_field0C = 0;
}

// 0xC16890 (vtable slot 0; scalar-deleting thunk 0xC16920 re-emitted by the compiler)
MeshBlock::~MeshBlock()
{
    // Clear() empties the buffers; m_skin, m_indices, m_verts then free their heap buffers in
    // member-reverse order via their implicit destructors.
    Clear();
}

// 0xC166E0 (also called from CPrimMesh::BindSkeleton on reset)
void MeshBlock::Clear()
{
    m_state   = 0;
    m_field08 = 0;
    m_field0C = 0;
    m_verts.clear();     // erase-all: live range collapses to the front, capacity kept
    m_indices.clear();
    m_skin.clear();
}

// 0xC1B040. Parameter is the geometry block S (CPrimMesh+0x3C); here the flat CPrimMesh.
// Not in the original (fix): the builder always reads the non-skinned vertex list m_vec44 and sizes by
// VertexCount(); for a 0x400 (skinned) or 0x800 mesh m_vec44 is empty, and the original's checked
// iterator terminated. Only the vertices m_vec44 holds are copied; the rest stay zeroed.
void MeshBlock::BuildVerticesAndIndices(const CPrimMesh& geom)
{
    int vertexCount = geom.VertexCount();
    m_verts.resize(vertexCount);
    int copyCount = vertexCount;
    if (copyCount > (int)geom.m_vec44.size())
        copyCount = (int)geom.m_vec44.size();
    for (int i = 0; i < copyCount; ++i)
    {
        const CPrimMesh::Elem44& src = geom.m_vec44[i];
        MeshBlockVertex& dst = m_verts[i];
        dst.pos[0]    = src.pos[0];
        dst.pos[1]    = src.pos[1];
        dst.pos[2]    = src.pos[2];
        dst.normal[0] = src.normal[0];
        dst.normal[1] = src.normal[1];
        dst.normal[2] = src.normal[2];
        dst.uv[0]     = src.uv[0];
        dst.uv[1]     = src.uv[1];
    }

    int triangleCount = (int)geom.m_vec6a.size();
    m_indices.resize(3 * triangleCount);
    for (int t = 0; t < triangleCount; ++t)
    {
        const CPrimMesh::Elem6& tri = geom.m_vec6a[t];
        m_indices[3 * t + 0] = tri.a;
        m_indices[3 * t + 1] = tri.b;
        m_indices[3 * t + 2] = tri.c;
    }
}

// 0xC1B1C0. skeleton = the CPrim* bound by BindSkeleton.
void MeshBlock::BuildTwoInfluenceSkinWeights(const CPrimMesh& geom, CPrim* skeleton)
{
    int vertexCount = geom.VertexCount();

    MeshBlockSkin emptySkin;
    emptySkin.bone[0] = -1;
    emptySkin.bone[1] = -1;
    emptySkin.pad     = 0;
    emptySkin.weight0 = 0.0f;
    m_skin.resize(vertexCount, emptySkin);

    for (int i = 0; i < vertexCount; ++i)
    {
        const MeshSkinWeights2& influences = geom.m_vec6b[i];

        MeshBlockSkin skin;
        skin.bone[0] = -1;
        skin.bone[1] = -1;
        skin.pad     = 0;
        skin.weight0 = 0.0f;

        float influenceWeight[2] = { 0.0f, 0.0f };
        float weightSum = 0.0f;

        for (int k = 0; k < 2; ++k)
        {
            BYTE nameIdx = influences.inf[k].nameIdx;
            if (nameIdx == 0xFF)           // sentinel: no further influence
                break;

            unsigned short packedWeight = influences.inf[k].weight;
            float weight = (packedWeight == 0xFFFF)
                               ? 1.0f
                               : (float)((double)packedWeight / 65535.0);

            int bone = static_cast<CPrimBranch*>(skeleton)->FindChildIndexByName(geom.m_vec28[nameIdx]);   // 0xBFA7B0
            if (bone >= 0)
            {
                skin.bone[k]       = (signed char)bone;
                influenceWeight[k] = weight;
                weightSum         += weight;
            }
            else
            {
                skin.bone[k]       = -1;
                influenceWeight[k] = 0.0f;
            }
        }

        if (weightSum > 0.0f)
            skin.weight0 = influenceWeight[0] / weightSum;

        m_skin[i] = skin;
    }

    m_state = 2;
}
