#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "BSLib/PoolStl.h"          // LVector
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolFaceDataBlock)

class CPrimMesh;

// FaceDataBlock (RTTI .?AUFaceDataBlock@@, a struct; no vftable; objengine\ResObject.cpp): the face data
// of one mesh in a material batch (MtlMeshDataBatch::m_listFaces) - which vertex block holds the mesh's
// vertices and the mesh's index list per level of detail, already rebased onto that block.
// Pool-allocated from g_poolFaceDataBlock (0x11133C8, CMemPool<"S00058", FaceDataBlock, 1000, 1>,
// element 0x5C); the pool's New (0xBDF570) runs only the five vector constructors, so the three header
// fields stay unset until MtlMeshDataBatch::AddMesh writes them.
struct FaceDataBlock
{
    enum { LOD_COUNT = 5 };

    // 0xBDF570 (inlined into the pool's New): the five empty index lists.
    FaceDataBlock() {}
    // The pool's Delete (inlined into MtlMeshDataBatch's destructor): ClearIndices, then the five vectors.
    ~FaceDataBlock() { ClearIndices(); }

    // 0xBD4BB0: empty every level's index list (capacity kept).
    void ClearIndices()
    {
        for (int i = 0; i < LOD_COUNT; ++i)
            avecLodIndices[i].erase(avecLodIndices[i].begin(), avecLodIndices[i].end());
    }

    int                    nBlockIndex;                 // +0x00 the MeshDataBlock (MtlMeshDataBatch::m_vecBlocks)
    int                    nMeshIndex;                  // +0x04 the mesh's index in the resource's mesh list
    CPrimMesh*             pMesh;                       // +0x08 borrowed
    LVector<WORD>::Type    avecLodIndices[LOD_COUNT];   // +0x0C the triangle indices per level of detail
};
C_ASSERT(offsetof(FaceDataBlock, nBlockIndex)    == 0x00);
C_ASSERT(offsetof(FaceDataBlock, pMesh)          == 0x08);
C_ASSERT(offsetof(FaceDataBlock, avecLodIndices) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(FaceDataBlock) == (sizeof(void*) == 8 ? 136 : 0x5C));

// 0x011133C8: the FaceDataBlock pool ("S00058"; static initialiser 0xD792D0).
extern CMemPool<0x5330303035380000ui64, FaceDataBlock, 1000, 1> g_poolFaceDataBlock;
