#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "BSLib/PoolStl.h"          // LVector / LList
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolMtlMeshDataBatch)

class CPrimMesh;
class CRTBranch;
class MeshDataBlock;
struct FaceDataBlock;

// MtlMeshDataBatch (RTTI .?AUMtlMeshDataBatch@@, a struct; no vftable; objengine\ResObject.cpp): the
// meshes of one material while CResObject::BuildRenderBuffers builds the render buffers. Their vertices
// are converted into vertex blocks (a block per bone palette for skinned meshes, else one), their faces
// into per-mesh FaceDataBlocks; the vertex buffer then takes the blocks in order and the index buffers
// the faces. Pool-allocated from g_poolMtlMeshDataBatch (0x1113420, CMemPool<"S00059", MtlMeshDataBatch,
// 1000, 1>, element 0x34); the builders create one per material and delete them when done.
struct MtlMeshDataBatch
{
    typedef LVector<MeshDataBlock*>::Type BlockVector;
    typedef LList<FaceDataBlock*>::Type   FaceList;

    // 0xBDF430 (run by the pool's New 0xBDF5E0)
    MtlMeshDataBatch();
    // 0xBD63F0 (run by the pool's Delete): return every block and face to its pool.
    ~MtlMeshDataBatch();

    // 0xBCE140: the vertex count of all blocks.
    int  SumVertexCounts() const;
    // 0xBD3440: the first block the bones of pMesh fit into (-1: none).
    int  FindCompatibleBlock(const CPrimMesh* pMesh);
    // 0xBE37E0: add mesh nMeshIndex of the resource: pick (or create) its vertex block, convert it into
    // the block with its face data (nKind MeshDataBlock::KIND_*; pBranch the skeleton of a skinned mesh).
    BOOL AddMesh(CRTBranch* pBranch, int nMeshIndex, CPrimMesh* pMesh, int nKind, BOOL bLod);

    int           m_nBaseVertex;   // +0x00 the first vertex of the batch in the resource's vertex buffer
    BlockVector   m_vecBlocks;     // +0x04 owned (g_poolMeshDataBlock)
    FaceList      m_listFaces;     // +0x14 owned (g_poolFaceDataBlock), one per mesh, in AddMesh order
    LVector<CPrimMesh*>::Type m_vecMeshes;   // +0x20 borrowed, parallel to m_listFaces
    DWORD         m_dw30;          // +0x30 the constructor sets 0; no reader found
};
C_ASSERT(offsetof(MtlMeshDataBatch, m_vecBlocks) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(MtlMeshDataBatch, m_listFaces) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(MtlMeshDataBatch, m_vecMeshes) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(MtlMeshDataBatch, m_dw30) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(sizeof(MtlMeshDataBatch) == (sizeof(void*) == 8 ? 80 : 0x34));

// 0x01113420: the MtlMeshDataBatch pool ("S00059"; static initialiser 0xD79310).
extern CMemPool<0x5330303035390000ui64, MtlMeshDataBatch, 1000, 1> g_poolMtlMeshDataBatch;
