#include "MeshDataBlock.h"
#include "FaceDataBlock.h"
#include "CPrimMesh.h"
#include "CRTBranch.h"            // FindSocketByName (the skeleton the bones bind to)
#include "CGlobalObj.h"           // g_GlobalObj.m_nMaxSkinBones / m_nMaxBoneInfluences
#include "BSLib/BSDebug.h"        // BSAssertDialog (0x49E490)
#include <intrin.h>               // __debugbreak
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
static_assert(sizeof(MeshDataBlock::MeshVertex) == offsetof(CPrimMesh::Elem44, field32),
              "MeshVertex matches the leading fields of Elem44");
#endif

// 0x01113528 "S00062" (static initialiser 0xD793D0).
CMemPool<0x5330303036320000ui64, MeshDataBlock, 1000, 1> g_poolMeshDataBlock;

namespace
{
    const char* const kResObjectCpp =
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResObject.cpp";

    // A packed influence weight: 0xFFFF is exactly 1, anything else weight / 65535.
    float UnpackWeight(unsigned short wWeight)
    {
        return wWeight == 0xFFFF ? 1.0f : static_cast<float>(wWeight / 65535.0);
    }

    void CopyMeshVertex(const CPrimMesh::Elem44& src, MeshDataBlock::MeshVertex* pOut)
    {
        for (int i = 0; i < 3; ++i)
        {
            pOut->pos[i]    = src.pos[i];
            pOut->normal[i] = src.normal[i];
        }
        pOut->uv[0] = src.uv[0];
        pOut->uv[1] = src.uv[1];
    }

    void CopyLightmapVertex(const CPrimMesh::Elem52& src, MeshDataBlock::LightmapVertex* pOut)
    {
        for (int i = 0; i < 3; ++i)
        {
            pOut->pos[i]    = src.pos[i];
            pOut->normal[i] = src.normal[i];
        }
        for (int i = 0; i < 2; ++i)
        {
            pOut->uv[i]  = src.uv[i];
            pOut->uv2[i] = src.uv2[i];
        }
    }

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    template <class T>
    void ReserveForAppend(typename LVector<T>::Type& vertices, size_t nAppend)
    {
        const size_t nSize = vertices.size();
        if (nAppend <= vertices.capacity() - nSize)
            return;
        const size_t nNeeded = nSize + nAppend;
        const size_t nDoubled = vertices.capacity() * 2;
        vertices.reserve(nNeeded > nDoubled ? nNeeded : nDoubled);
    }
#endif
}

// 0xBE0780: the vptr is installed by the compiler; the four vectors and the map default-construct empty
// (each inlined control set to its empty state, the map allocating its _Tree sentinel head). The
// original also zeroes the trailing scalar; m_nKind is left indeterminate by the original and zeroed
// here for safety.
MeshDataBlock::MeshDataBlock()
    : m_nKind(0)
    , m_nBaseVertex(0)
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    , m_nDirectVertexCount(0)
#endif
{
}

// 0xBDFC50: the compiler destroys the members in reverse declaration order (palette, map, lightmap,
// skinned, mesh vertices), matching the original's reverse-construction teardown.
MeshDataBlock::~MeshDataBlock()
{
}

// 0xBDEF20 (+ tail 0xBD5DA0): empty every container without releasing capacity. The original clears in
// the order map, palette, then (in the tail helper) mesh, lightmap, skinned vertices.
void MeshDataBlock::Clear()
{
    m_mapVertexRemap.clear();
    m_vecBonePalette.clear();
    m_vecMeshVertices.clear();
    m_vecLightmapVertices.clear();
    m_vecSkinnedVertices.clear();
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    m_nDirectVertexCount = 0;
#endif
}

// 0xBD3350
BOOL MeshDataBlock::CanAddMeshBones(const CPrimMesh* pMesh, int* pnNewBones)
{
    const int nPalette = static_cast<int>(m_vecBonePalette.size());
    const int nMeshBones = static_cast<int>(pMesh->m_vec28.size());
    if (static_cast<unsigned int>(nPalette + nMeshBones) <= static_cast<unsigned int>(g_GlobalObj.m_nMaxSkinBones))
        return TRUE;

    *pnNewBones = 0;
    for (LVector<LString>::Type::const_iterator it = pMesh->m_vec28.begin(); it != pMesh->m_vec28.end(); ++it)
    {
        if (FindBoneByName(&*it) == -1)
            ++*pnNewBones;
    }
    return static_cast<int>(m_vecBonePalette.size()) + *pnNewBones <= g_GlobalObj.m_nMaxSkinBones;
}

// 0xBD3220
int MeshDataBlock::FindBoneByName(const LString* name) const
{
    int nIndex = 0;
    for (LVector<BonePaletteEntry>::Type::const_iterator it = m_vecBonePalette.begin();
         it != m_vecBonePalette.end(); ++it, ++nIndex)
    {
        if (CompareStringA(LOCALE_USER_DEFAULT, 0, name->c_str(), -1, it->strName.c_str(), -1) == CSTR_EQUAL)
            return nIndex;
    }
    return -1;
}

// 0xBD32E0
int MeshDataBlock::FindBoneBySocket(int nSocketIndex) const
{
    int nIndex = 0;
    for (LVector<BonePaletteEntry>::Type::const_iterator it = m_vecBonePalette.begin();
         it != m_vecBonePalette.end(); ++it, ++nIndex)
    {
        if (it->nSocketIndex == nSocketIndex)
            return nIndex;
    }
    return -1;
}

// 0xBE3540 (original __thiscall with four stack arguments, retn 10h).
int MeshDataBlock::BuildFaceDataAndLods(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace, BOOL bLod)
{
    const int nBase = GetVertexCount();
    pFace->avecLodIndices[0].resize(3 * pMesh->m_vec6a.size(), 0);
    if (!bLod)
        return ConvertMeshVerticesAndPalette(pBranch, pMesh, pFace, m_nKind);

    int nTriangles = 0;
    switch (m_nKind)
    {
    case KIND_MESH:     nTriangles = RemapSimpleMeshTriangles(pBranch, pMesh, pFace);    break;
    case KIND_SKINNED:  nTriangles = RemapWeightedMeshTriangles(pBranch, pMesh, pFace);  break;
    case KIND_LIGHTMAP: nTriangles = RemapAlternateMeshTriangles(pBranch, pMesh, pFace); break;
    }

    // The coarser levels: the mesh's own LOD index list through the vertex remap, or a copy of the
    // previous level when the mesh has none for this level.
    for (int nLod = 1; nLod < FaceDataBlock::LOD_COUNT; ++nLod)
    {
        LVector<WORD>::Type& vecIndices = pFace->avecLodIndices[nLod];
        vecIndices.erase(vecIndices.begin(), vecIndices.end());
        const LVector<unsigned short>::Type& vecSource = pMesh->m_wideVec[nLod];
        if (!vecSource.empty())
        {
            vecIndices.resize(vecSource.size(), 0);
            if (vecIndices.empty() && !BSAssertDialog(2832, kResObjectCpp, "pFDB->Indices[iLOD].size() > 0"))
                __debugbreak();
            for (size_t i = 0; i < vecSource.size(); ++i)
                vecIndices[i] = static_cast<WORD>(m_mapVertexRemap[nBase + vecSource[i]]);
        }
        else
        {
            const LVector<WORD>::Type& vecPrevious = pFace->avecLodIndices[nLod - 1];
            vecIndices.assign(vecPrevious.begin(), vecPrevious.end());
            if (vecIndices.empty() && !BSAssertDialog(2844, kResObjectCpp, "pFDB->Indices[iLOD].size() > 0"))
                __debugbreak();
        }
    }
    return nTriangles;
}

// Shared body of 0xBE28D0 (skinned case) and 0xBE2F80.
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
void MeshDataBlock::PrepareSkinnedLookup(CRTBranch* pBranch, CPrimMesh* pMesh, SkinnedLookupCache& cache)
{
    const size_t nNames = pMesh->m_vec28.size();
    cache.vecSocketByBoneName.resize(nNames);
    for (size_t i = 0; i < nNames; ++i)
    {
        int nSocketIndex = -1;
        pBranch->FindSocketByName(&pMesh->m_vec28[i], &nSocketIndex);
        cache.vecSocketByBoneName[i] = nSocketIndex;
    }
    cache.vecPaletteSlotBySocket.assign(static_cast<size_t>(pBranch->m_sockets.size()), -1);
}

void MeshDataBlock::BuildSkinnedVertex(CRTBranch* pBranch, CPrimMesh* pMesh, int nVertex, int* pnSocketIndex,
                                       int anBoneSlots[2], SkinnedLookupCache& cache, SkinnedVertex* pOut)
#else
void MeshDataBlock::BuildSkinnedVertex(CRTBranch* pBranch, CPrimMesh* pMesh, int nVertex, int* pnSocketIndex,
                                       int anBoneSlots[2], SkinnedVertex* pOut)
#endif
{
    const CPrimMesh::Elem44& src = pMesh->m_vec44[nVertex];
    for (int i = 0; i < 3; ++i)
    {
        pOut->pos[i]    = src.pos[i];
        pOut->normal[i] = src.normal[i];
    }
    pOut->uv[0]   = src.uv[0];
    pOut->uv[1]   = src.uv[1];
    pOut->fWeight = 0.0f;

    if (pMesh->m_vec6b.empty())
    {
        pOut->dwBoneSlots = 0;
        pOut->fWeight     = 1.0f;
        return;
    }

    const MeshSkinWeights2& weights = pMesh->m_vec6b[nVertex];
    float fSum = 0.0f;
    for (int k = 0; k < 2 && k < g_GlobalObj.m_nMaxBoneInfluences; ++k)
    {
        const MeshSkinWeights2::Influence& influence = weights.inf[k];
        if (influence.nameIdx == 0xFF)
            continue;   // the slot stays 0 (the callers clear both per vertex)
        const float fWeight = UnpackWeight(influence.weight);
        const LString& strBone = pMesh->m_vec28[influence.nameIdx];
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        *pnSocketIndex = cache.vecSocketByBoneName[influence.nameIdx];
#else
        *pnSocketIndex = -1;   // FindSocketByName writes the index only when it finds the bone
        pBranch->FindSocketByName(&strBone, pnSocketIndex);
#endif
        if (*pnSocketIndex < 0)
        {
            anBoneSlots[k] = 0;
            continue;
        }
        fSum += fWeight;
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        int nSlot = -1;
        const bool bCacheable = static_cast<size_t>(*pnSocketIndex) < cache.vecPaletteSlotBySocket.size();
        if (bCacheable)
            nSlot = cache.vecPaletteSlotBySocket[*pnSocketIndex];
        if (nSlot == -1)
        {
            nSlot = FindBoneBySocket(*pnSocketIndex);
            if (nSlot == -1 && static_cast<int>(m_vecBonePalette.size()) < g_GlobalObj.m_nMaxSkinBones)
            {
                // A new palette entry; a full palette leaves the influence unbound (slot 0).
                BonePaletteEntry entry;
                entry.nSocketIndex = *pnSocketIndex;
                entry.strName.assign(strBone, 0, LString::npos);
                nSlot = static_cast<int>(m_vecBonePalette.size());
                m_vecBonePalette.push_back(entry);
            }
            if (bCacheable && nSlot != -1)
                cache.vecPaletteSlotBySocket[*pnSocketIndex] = nSlot;
        }
#else
        int nSlot = FindBoneBySocket(*pnSocketIndex);
        if (nSlot == -1 && static_cast<int>(m_vecBonePalette.size()) < g_GlobalObj.m_nMaxSkinBones)
        {
            // A new palette entry; a full palette leaves the influence unbound (slot 0).
            BonePaletteEntry entry;
            entry.nSocketIndex = *pnSocketIndex;
            entry.strName.assign(strBone, 0, LString::npos);
            nSlot = static_cast<int>(m_vecBonePalette.size());
            m_vecBonePalette.push_back(entry);
        }
#endif
        anBoneSlots[k] = nSlot + 1;
    }

    pOut->dwBoneSlots = anBoneSlots[0] + (anBoneSlots[1] << 8);
    if (fSum != 0.0f)
        pOut->fWeight = UnpackWeight(weights.inf[0].weight) / fSum;
}

// 0xBE28D0 (third stack argument = m_nKind).
int MeshDataBlock::ConvertMeshVerticesAndPalette(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace,
                                                 int nKind)
{
    const int nBase = GetVertexCount();
    if (nKind == KIND_SKINNED)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        LVector<SkinnedVertex>::Type& vertices = m_vecSkinnedVertices;
        const size_t nAdd = pMesh->m_vec44.size();
        ReserveForAppend<SkinnedVertex>(vertices, nAdd);
        const size_t nOld = vertices.size();
        if (nAdd)
        {
            SkinnedLookupCache cache;
            PrepareSkinnedLookup(pBranch, pMesh, cache);
            vertices.resize(nOld + nAdd);
            SkinnedVertex* pOut = vertices.data() + nOld;
            for (int nVertex = 0; nVertex < static_cast<int>(nAdd); ++nVertex, ++pOut)
            {
                int nSocketIndex = -1;
                int anBoneSlots[2] = { 0, 0 };
                BuildSkinnedVertex(pBranch, pMesh, nVertex, &nSocketIndex, anBoneSlots, cache, pOut);
            }
        }
#else
        for (int nVertex = 0; nVertex < static_cast<int>(pMesh->m_vec44.size()); ++nVertex)
        {
            int nSocketIndex = -1;
            int anBoneSlots[2] = { 0, 0 };
            SkinnedVertex vertex;
            BuildSkinnedVertex(pBranch, pMesh, nVertex, &nSocketIndex, anBoneSlots, &vertex);
            m_vecSkinnedVertices.push_back(vertex);
        }
#endif
    }
    else if (nKind == KIND_LIGHTMAP)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        LVector<LightmapVertex>::Type& vertices = m_vecLightmapVertices;
        const size_t nAdd = pMesh->m_vec52.size();
        ReserveForAppend<LightmapVertex>(vertices, nAdd);
        const size_t nOld = vertices.size();
        if (nAdd)
        {
            vertices.resize(nOld + nAdd);
            LightmapVertex* pOut = vertices.data() + nOld;
            for (LVector<CPrimMesh::Elem52>::Type::const_iterator it = pMesh->m_vec52.begin();
                 it != pMesh->m_vec52.end(); ++it, ++pOut)
                CopyLightmapVertex(*it, pOut);
        }
#else
        for (LVector<CPrimMesh::Elem52>::Type::const_iterator it = pMesh->m_vec52.begin();
             it != pMesh->m_vec52.end(); ++it)
        {
            LightmapVertex vertex;
            CopyLightmapVertex(*it, &vertex);
            m_vecLightmapVertices.push_back(vertex);
        }
#endif
    }
    else if (nKind == KIND_MESH)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        // Unskinned non-LOD vertices are copied straight from the source mesh to the vertex buffer.
        m_nDirectVertexCount += static_cast<int>(pMesh->m_vec44.size());
#else
        for (LVector<CPrimMesh::Elem44>::Type::const_iterator it = pMesh->m_vec44.begin();
             it != pMesh->m_vec44.end(); ++it)
        {
            MeshVertex vertex;
            CopyMeshVertex(*it, &vertex);
            m_vecMeshVertices.push_back(vertex);
        }
#endif
    }

    // Every triangle corner rebased onto the block.
    LVector<WORD>::Type& vecIndices = pFace->avecLodIndices[0];
    size_t nSlot = 0;
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    WORD* pIndices = vecIndices.data();
    const CPrimMesh::Elem6* pTriangles = pMesh->m_vec6a.data();
    const size_t nTriangles = pMesh->m_vec6a.size();
    for (size_t i = 0; i < nTriangles; ++i)
    {
        const short anCorner[3] = { static_cast<short>(pTriangles[i].a), static_cast<short>(pTriangles[i].b),
                                    static_cast<short>(pTriangles[i].c) };
        for (int k = 0; k < 3; ++k)
        {
            const int nVertexId = nBase + anCorner[k];
            if (nVertexId >= 0x10000 && !BSAssertDialog(2530, kResObjectCpp, "nVID < 65536"))
                __debugbreak();
            pIndices[nSlot++] = static_cast<WORD>(nVertexId);
        }
    }
#else
    for (LVector<CPrimMesh::Elem6>::Type::const_iterator it = pMesh->m_vec6a.begin(); it != pMesh->m_vec6a.end(); ++it)
    {
        const short anCorner[3] = { static_cast<short>(it->a), static_cast<short>(it->b), static_cast<short>(it->c) };
        for (int k = 0; k < 3; ++k)
        {
            const int nVertexId = nBase + anCorner[k];
            if (nVertexId >= 0x10000 && !BSAssertDialog(2530, kResObjectCpp, "nVID < 65536"))
                __debugbreak();
            vecIndices[nSlot++] = static_cast<WORD>(nVertexId);
        }
    }
#endif
    return static_cast<int>(pMesh->m_vec6a.size());
}

BOOL MeshDataBlock::LookupRemappedVertex(unsigned int dwKey, int* pnVertex) const
{
    LMap<unsigned int, int>::Type::const_iterator it = m_mapVertexRemap.find(dwKey);
    if (it == m_mapVertexRemap.end() || it->second == -1)
        return FALSE;
    *pnVertex = it->second;
    return TRUE;
}

void MeshDataBlock::StoreRemappedIndex(FaceDataBlock* pFace, int nSlot, int nVertex, int nAssertLine)
{
    if (nVertex >= 0x10000 && !BSAssertDialog(nAssertLine, kResObjectCpp, "nNew < 65536"))
        __debugbreak();
    pFace->avecLodIndices[0][nSlot] = static_cast<WORD>(nVertex);
}

// 0xBDF1F0: KIND_MESH vertices from m_vec44.
int MeshDataBlock::RemapSimpleMeshTriangles(CRTBranch* /*pBranch*/, CPrimMesh* pMesh, FaceDataBlock* pFace)
{
    const int nBase = GetVertexCount();
    int nSlot = 0;
    int nTriangles = 0;
    for (LVector<CPrimMesh::Elem6>::Type::const_iterator it = pMesh->m_vec6a.begin(); it != pMesh->m_vec6a.end();
         ++it, ++nTriangles)
    {
        const short anCorner[3] = { static_cast<short>(it->a), static_cast<short>(it->b), static_cast<short>(it->c) };
        for (int k = 0; k < 3; ++k)
        {
            const unsigned int dwKey = anCorner[k] + nBase;
            int nNew;
            if (!LookupRemappedVertex(dwKey, &nNew))
            {
                MeshVertex vertex;
                CopyMeshVertex(pMesh->m_vec44[anCorner[k]], &vertex);
                nNew = static_cast<int>(m_vecMeshVertices.size());
                m_vecMeshVertices.push_back(vertex);
                m_mapVertexRemap[dwKey] = nNew;
            }
            StoreRemappedIndex(pFace, nSlot++, nNew, 2790);
        }
    }
    return nTriangles;
}

// 0xBDEF90: KIND_LIGHTMAP vertices from m_vec52.
int MeshDataBlock::RemapAlternateMeshTriangles(CRTBranch* /*pBranch*/, CPrimMesh* pMesh, FaceDataBlock* pFace)
{
    const int nBase = GetVertexCount();
    int nSlot = 0;
    int nTriangles = 0;
    for (LVector<CPrimMesh::Elem6>::Type::const_iterator it = pMesh->m_vec6a.begin(); it != pMesh->m_vec6a.end();
         ++it, ++nTriangles)
    {
        const short anCorner[3] = { static_cast<short>(it->a), static_cast<short>(it->b), static_cast<short>(it->c) };
        for (int k = 0; k < 3; ++k)
        {
            const unsigned int dwKey = anCorner[k] + nBase;
            int nNew;
            if (!LookupRemappedVertex(dwKey, &nNew))
            {
                LightmapVertex vertex;
                CopyLightmapVertex(pMesh->m_vec52[anCorner[k]], &vertex);
                nNew = static_cast<int>(m_vecLightmapVertices.size());
                m_vecLightmapVertices.push_back(vertex);
                m_mapVertexRemap[dwKey] = nNew;
            }
            StoreRemappedIndex(pFace, nSlot++, nNew, 2740);
        }
    }
    return nTriangles;
}

// 0xBE2F80: KIND_SKINNED vertices from m_vec44 + m_vec6b. A negative corner index writes nothing; the
// index slot is the corner's own (triangle * 3 + corner).
int MeshDataBlock::RemapWeightedMeshTriangles(CRTBranch* pBranch, CPrimMesh* pMesh, FaceDataBlock* pFace)
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    SkinnedLookupCache cache;
    PrepareSkinnedLookup(pBranch, pMesh, cache);
#endif
    const int nBase = GetVertexCount();
    int nTriangles = 0;
    for (LVector<CPrimMesh::Elem6>::Type::const_iterator it = pMesh->m_vec6a.begin(); it != pMesh->m_vec6a.end();
         ++it, ++nTriangles)
    {
        const short anCorner[3] = { static_cast<short>(it->a), static_cast<short>(it->b), static_cast<short>(it->c) };
        for (int k = 0; k < 3; ++k)
        {
            const int nVertex = anCorner[k];
            if (nVertex < 0)
                continue;
            const unsigned int dwKey = nVertex + nBase;
            int nNew;
            if (!LookupRemappedVertex(dwKey, &nNew))
            {
                // Fresh per vertex here, unlike 0xBE28D0.
                int nSocketIndex = -1;
                int anBoneSlots[2] = { 0, 0 };
                SkinnedVertex vertex;
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
                BuildSkinnedVertex(pBranch, pMesh, nVertex, &nSocketIndex, anBoneSlots, cache, &vertex);
#else
                BuildSkinnedVertex(pBranch, pMesh, nVertex, &nSocketIndex, anBoneSlots, &vertex);
#endif
                nNew = static_cast<int>(m_vecSkinnedVertices.size());
                m_vecSkinnedVertices.push_back(vertex);
                m_mapVertexRemap[dwKey] = nNew;
            }
            StoreRemappedIndex(pFace, nTriangles * 3 + k, nNew, 2684);
        }
    }
    return nTriangles;
}
