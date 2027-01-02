#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LVector / LMap / LString over the client's pooled allocator (allocator_nonthread)
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolMeshDataBlock)

class CPrimMesh;
class CRTBranch;
struct FaceDataBlock;

// MeshDataBlock (RTTI .?AVMeshDataBlock@@, vftable ??_7MeshDataBlock@@6B@ @0x00E0B508, single slot =
// the virtual destructor). Root class, size 0x58. Source: objengine\ResObject.cpp.
//
// One vertex block of a material batch (MtlMeshDataBatch::m_vecBlocks): the converted vertices of the
// meshes that share it (in one of three vertex formats, by m_nKind), the remap of each source vertex to
// its block vertex, and - for skinned blocks - the bone palette the block's vertices index (at most
// g_GlobalObj.m_nMaxSkinBones entries; a skinned mesh whose bones do not fit goes into a new block).
//
// EXACT byte layout verified against the ctor (0xBE0780), the destructor (0xBDFC50, which releases the
// five containers in reverse order) and Clear (0xBDEF20 + its tail helper 0xBD5DA0). Each pooled
// std::vector control is 0x10 (proxy+first+last+end, _SECURE_SCL=1); the std::map control is 0x0C.
// The vector / map member bodies the decompiler shows inline (push_back 0xBDDEE0 / 0xBDDF70 / 0xBDE010 /
// 0xBE17B0, operator[] 0xBDE0B0, find 0xBD3DE0, resize 0xBDCD70) are the library's.
class MeshDataBlock
{
public:
    enum
    {
        KIND_MESH     = 0,   // m_nKind: XYZ|NORMAL|TEX1 vertices (m_vecMeshVertices)
        KIND_SKINNED  = 1,   // m_nKind: bone-skinned XYZB2|NORMAL|TEX1 vertices (m_vecSkinnedVertices)
        KIND_LIGHTMAP = 2    // m_nKind: XYZ|NORMAL|TEX2 lightmap vertices (m_vecLightmapVertices)
    };

    // The block vertex formats (the vertex-buffer strides of CResObject's Create*VertexBuffer).
    struct MeshVertex                 // 32 bytes, from CPrimMesh::Elem44
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        // Every field is written from the source vertex after resize(); an empty default constructor
        // keeps resize() from zero-filling the block first.
        MeshVertex() {}
#endif
        float pos[3];                 // +0x00
        float normal[3];              // +0x0C
        float uv[2];                  // +0x18
    };
    struct SkinnedVertex              // 40 bytes, from CPrimMesh::Elem44 + MeshSkinWeights2
    {
        float pos[3];                 // +0x00
        float fWeight;                // +0x0C the first influence's share (the second is 1 - fWeight)
        DWORD dwBoneSlots;            // +0x10 palette slot + 1 of influence 0 (byte 0) and 1 (byte 1);
                                      //       0 = no bone
        float normal[3];              // +0x14
        float uv[2];                  // +0x20
    };
    struct LightmapVertex             // 40 bytes, from CPrimMesh::Elem52
    {
        float pos[3];                 // +0x00
        float normal[3];              // +0x0C
        float uv[2];                  // +0x18
        float uv2[2];                 // +0x20
    };
    // A bone palette entry: the skeleton socket the render range uploads and the mesh bone's name.
    struct BonePaletteEntry
    {
        int     nSocketIndex;         // +0x00 the bone's index in the skeleton branch's sockets
        LString strName;              // +0x04 the bone name (the mesh's bone-name list entry)
    };

    // 0xBE0780 (runs from the pool New thunk 0xBE08B0): installs the vptr, default-constructs the five
    // empty containers and clears the trailing scalar. m_nKind is left uninitialized by the original;
    // it is zeroed here to avoid reading an indeterminate value.
    MeshDataBlock();

    // vtable slot 0 (dtor 0xBDFC50; scalar-deleting thunk 0xBE0820, compiler re-emitted): release all
    // five containers (reverse construction order).
    virtual ~MeshDataBlock();

    // 0xBDEF20: clear every container (map, palette, mesh, lightmap, skinned vertices) without releasing
    // capacity; scalars are untouched.
    void Clear();

    // 0xBCB520: the vertex count of the block's kind.
    int GetVertexCount() const
    {
        switch (m_nKind)
        {
        case KIND_MESH:
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
            return static_cast<int>(m_vecMeshVertices.size()) + m_nDirectVertexCount;
#else
            return static_cast<int>(m_vecMeshVertices.size());
#endif
        case KIND_SKINNED:  return static_cast<int>(m_vecSkinnedVertices.size());
        case KIND_LIGHTMAP: return static_cast<int>(m_vecLightmapVertices.size());
        }
        return 0;
    }

    // 0xBD3350 (original __stdcall(block, &mesh->geometry, &nNewBones)): the mesh's bones fit next to the
    // block's palette (g_GlobalObj.m_nMaxSkinBones). Only when the plain sum does not fit, *pnNewBones
    // counts the mesh bones the palette does not hold yet and the test uses that count.
    BOOL CanAddMeshBones(const CPrimMesh* pMesh, int* pnNewBones);
    // 0xBD3220: the palette entry named name (CompareStringA, user locale), -1 when none.
    int FindBoneByName(const LString* name) const;
    // 0xBD32E0: the palette entry of skeleton socket nSocketIndex, -1 when none.
    int FindBoneBySocket(int nSocketIndex) const;

    // 0xBE3540: convert pMesh's vertices into the block and fill pFace's index list per level of detail
    // (pBranch: the skeleton branch the bones bind to). Returns the triangle count.
    int BuildFaceDataAndLods(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace, BOOL bLod);

private:
    // 0xBE28D0: append every vertex of pMesh in the format nKind and fill the first index list with the
    // rebased triangle indices (no LOD: no vertex sharing). Returns the triangle count.
    int ConvertMeshVerticesAndPalette(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace, int nKind);
    // 0xBDF1F0 / 0xBE2F80 / 0xBDEF90: the LOD path per kind - append only the vertices the triangles use
    // (once each, through m_mapVertexRemap) and write their block indices. Return the triangle count.
    int RemapSimpleMeshTriangles(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace);
    int RemapWeightedMeshTriangles(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace);
    int RemapAlternateMeshTriangles(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace);

    // The skinned vertex of source vertex nVertex (shared by 0xBE28D0 and 0xBE2F80): position, normal and
    // uv from m_vec44 and the bone slots / weight from its two influences, adding unknown bones to the
    // palette. pnSocketIndex / anBoneSlots are the callers' per-vertex locals.
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    // Per-mesh lookup results: the mesh's bone names resolved once against the branch sockets, and the
    // block palette slot cached per skeleton socket index.
    struct SkinnedLookupCache
    {
        LVector<int>::Type vecSocketByBoneName;    // m_vec28 index -> socket index (-1: none)
        LVector<int>::Type vecPaletteSlotBySocket; // socket index -> palette slot (-1: not cached)
    };
    void PrepareSkinnedLookup(CRTBranch* pBranch, CPrimMesh* pMesh, SkinnedLookupCache& cache);
    void BuildSkinnedVertex(CRTBranch* pBranch, CPrimMesh* pMesh, int nVertex, int* pnSocketIndex,
                            int anBoneSlots[2], SkinnedLookupCache& cache, SkinnedVertex* pOut);
#else
    void BuildSkinnedVertex(CRTBranch* pBranch, CPrimMesh* pMesh, int nVertex, int* pnSocketIndex,
                            int anBoneSlots[2], SkinnedVertex* pOut);
#endif
    // The LOD paths' remap lookup (inlined find 0xBD3DE0): the block vertex already made for dwKey, FALSE
    // when there is none or its value is -1.
    BOOL LookupRemappedVertex(unsigned int dwKey, int* pnVertex) const;
    // The LOD paths' index store: pFace's first index list slot nSlot = nVertex (asserts nNew < 65536).
    static void StoreRemappedIndex(FaceDataBlock* pFace, int nSlot, int nVertex, int nAssertLine);

public:
    // ---- byte layout (vptr occupies +0x00) ----------------------------------------------------------
    int                              m_nKind;               // +0x04 KIND_* (MtlMeshDataBatch::AddMesh; the
                                                            //       ctor leaves it unset)
    LVector<MeshVertex>::Type        m_vecMeshVertices;     // +0x08 KIND_MESH vertices
    LVector<SkinnedVertex>::Type     m_vecSkinnedVertices;  // +0x18 KIND_SKINNED vertices
    LVector<LightmapVertex>::Type    m_vecLightmapVertices; // +0x28 KIND_LIGHTMAP vertices
    LMap<unsigned int, int>::Type    m_mapVertexRemap;      // +0x38 (block vertex count at the mesh's
                                                            //       start + source vertex) -> block vertex
    LVector<BonePaletteEntry>::Type  m_vecBonePalette;      // +0x44 the bones the block's vertices index
    int                              m_nBaseVertex;         // +0x54 ctor = 0: the block's first vertex in
                                                            //       the resource's vertex buffer
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    int                              m_nDirectVertexCount;  // unskinned non-LOD mesh vertices copied
                                                            // straight from the source mesh to the VB
#endif
};

static_assert(sizeof(MeshDataBlock::MeshVertex) == 32, "the vertex format");
static_assert(sizeof(MeshDataBlock::SkinnedVertex) == 40 && sizeof(MeshDataBlock::LightmapVertex) == 40, "the vertex format");

// 0x01113528: the MeshDataBlock pool ("S00062"; static initialiser 0xD793D0).
extern CMemPool<0x5330303036320000ui64, MeshDataBlock, 1000, 1> g_poolMeshDataBlock;
