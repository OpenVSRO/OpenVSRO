#include "MtlMeshDataBatch.h"
#include "MeshDataBlock.h"
#include "FaceDataBlock.h"

// 0x01113420 "S00059" (static initialiser 0xD79310).
CMemPool<0x5330303035390000ui64, MtlMeshDataBatch, 1000, 1> g_poolMtlMeshDataBatch;
// 0x011133C8 "S00058" (static initialiser 0xD792D0).
CMemPool<0x5330303035380000ui64, FaceDataBlock, 1000, 1> g_poolFaceDataBlock;

// 0xBDF430
MtlMeshDataBatch::MtlMeshDataBatch()
    : m_nBaseVertex(0)
    , m_dw30(0)
{
}

// 0xBD63F0
MtlMeshDataBatch::~MtlMeshDataBatch()
{
    m_vecMeshes.erase(m_vecMeshes.begin(), m_vecMeshes.end());

    for (BlockVector::iterator it = m_vecBlocks.begin(); it != m_vecBlocks.end(); ++it)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        delete *it;
#else
        g_poolMeshDataBlock.Delete(*it);
#endif
    }
    m_vecBlocks.erase(m_vecBlocks.begin(), m_vecBlocks.end());

    for (FaceList::iterator it = m_listFaces.begin(); it != m_listFaces.end(); ++it)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        delete *it;
#else
        g_poolFaceDataBlock.Delete(*it);
#endif
    }
    m_listFaces.clear();
}

// 0xBCE140
int MtlMeshDataBatch::SumVertexCounts() const
{
    int nVertices = 0;
    for (int i = 0; i < static_cast<int>(m_vecBlocks.size()); ++i)
        nVertices += m_vecBlocks[i]->GetVertexCount();
    return nVertices;
}

// 0xBD3440
int MtlMeshDataBatch::FindCompatibleBlock(const CPrimMesh* pMesh)
{
    int nNewBones = 0;
    int nIndex = 0;
    for (BlockVector::iterator it = m_vecBlocks.begin(); it != m_vecBlocks.end(); ++it, ++nIndex)
    {
        if ((*it)->CanAddMeshBones(pMesh, &nNewBones))
            return nIndex;
    }
    return -1;
}

// 0xBE37E0
BOOL MtlMeshDataBatch::AddMesh(CRTBranch* pBranch, int nMeshIndex, CPrimMesh* pMesh, int nKind, BOOL bLod)
{
    MeshDataBlock* pBlock;
    int nBlock;
    if (nKind & MeshDataBlock::KIND_SKINNED)
    {
        // A skinned mesh goes into the first block with room for its bones, else a new block.
        nBlock = FindCompatibleBlock(pMesh);
        if (nBlock == -1)
        {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
            pBlock = new MeshDataBlock;
#else
            pBlock = g_poolMeshDataBlock.New();
#endif
            pBlock->m_nKind = nKind;
            nBlock = static_cast<int>(m_vecBlocks.size());
            m_vecBlocks.push_back(pBlock);
        }
        else
        {
            pBlock = m_vecBlocks[nBlock];
        }
    }
    else
    {
        // Every other mesh shares the one block.
        nBlock = 0;
        if (m_vecBlocks.empty())
        {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
            MeshDataBlock* pNew = new MeshDataBlock;
#else
            MeshDataBlock* pNew = g_poolMeshDataBlock.New();
#endif
            pNew->m_nKind = nKind;
            m_vecBlocks.push_back(pNew);
        }
        pBlock = m_vecBlocks[0];
    }

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    FaceDataBlock* pFace = new FaceDataBlock;
#else
    FaceDataBlock* pFace = g_poolFaceDataBlock.New();
#endif
    pFace->nBlockIndex = nBlock;
    pFace->nMeshIndex  = nMeshIndex;
    pFace->pMesh       = pMesh;
    pBlock->BuildFaceDataAndLods(pBranch, pMesh, pFace, bLod);

    m_listFaces.push_back(pFace);
    m_vecMeshes.push_back(pMesh);
    return TRUE;
}
