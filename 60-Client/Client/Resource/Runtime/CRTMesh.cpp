#include "CRTMesh.h"
#include "Client/Resource/Prim/CPrimMesh.h"         // the bound primitive (m_node254: its skinned navigation sub-mesh)
#include "Client/Object/CCompoundObj.h"      // SCompoundBounds / SCompoundMatrix
#include "EngineCommon/EngineMath.h"   // Vector3::TransformCoord (0x410C30), Matrix44
#include <string.h>             // memcpy
#include <stdlib.h>
#include <new>

// 0x01114260 "S00046" (static initialiser 0xD7A460).
CMemPool<0x5330303034360000ui64, CRTMesh, 1000, 1> g_poolRTMesh;

// 0x0C336F0
CRTMesh::CRTMesh()
{
    // The compiler installs the vptr. Clear the borrowed primitive and both owned buffers; m_field10 is
    // seeded to 1.
    m_primitive = 0;
    m_field10 = 1;
    m_field08 = 0;
    m_field0C = 0;
    m_bufferA = 0;
    m_bufferB = 0;
    m_flag1C = 0;
}

// 0x0C33720: reinstall the vptr and free both owned buffers (the borrowed primitive is not released).
CRTMesh::~CRTMesh()
{
    if ( m_bufferA )
    {
        free(m_bufferA);
        m_bufferA = 0;
    }
    if ( m_bufferB )
    {
        free(m_bufferB);
        m_bufferB = 0;
    }
}

// 0x0C34DA0 (vftable slot 1): bind the primitive and allocate the two per-vertex buffers from its vertex
// count. Returns 1 when a primitive is supplied, else 0.
int CRTMesh::Initialize(CPrimMesh* primitive)
{
    if ( !primitive )
        return 0;

    m_primitive = primitive;
    // The buffers follow the primitive's skinned navigation sub-mesh (CPrimMesh +0x254), when it has one.
    const SkinedNavMesh* navMesh = primitive->m_node254;
    if ( navMesh )
    {
        int vertexCount = static_cast<int>(navMesh->m_verts.size());

        int wordCount = 2 * vertexCount;
        m_bufferA = ::operator new(8 * vertexCount);
        unsigned int* words = (unsigned int*)m_bufferA;
        for ( int i = 0; i < wordCount; ++i )
            words[i] = 0;

        m_bufferB = ::operator new(12 * static_cast<int>(navMesh->m_verts.size()));
    }
    return 1;
}

// 0x0C362C0. A primitive in the 80-byte format counts its 80-byte vertices but reads the 44-byte vector
// (the original's checked index then fails when that vector is shorter).
void CRTMesh::TransformVerticesIntoBounds(SCompoundBounds* pBounds, const SCompoundMatrix* pMatrix)
{
    CPrimMesh* pPrim = m_primitive;
    if ( !pPrim || !pMatrix )
        return;
    const int nCount = pPrim->VertexCount();
    const bool bLightmapFormat = (pPrim->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP) != 0;
    Matrix44 rotation;
    memcpy(&rotation, pMatrix, sizeof(rotation));
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    for ( int i = 0; i < nCount; ++i )
    {
        const float* pPos = bLightmapFormat ? pPrim->m_vec52[i].pos : pPrim->m_vec44[i].pos;
        Vector3 vPos;
        vPos.x = pPos[0];
        vPos.y = pPos[1];
        vPos.z = pPos[2];
        Vector3 vOut;
        Vector3::TransformCoord(&vOut, &vPos, &rotation);
        const SCompoundVec3 pt = { vOut.x, vOut.y, vOut.z };
        pBounds->Expand(pt);
    }
}
