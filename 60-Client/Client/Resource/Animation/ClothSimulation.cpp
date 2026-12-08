#include "ClothSimulation.h"
#include "Client/Resource/Runtime/CRTMeshDynamic.h"   // the particle state (m_dynVertices) and the primitive's cloth data
#include "Client/Resource/Prim/CPrimMesh.h"
#include "Client/Resource/Runtime/CRTGeometry.h"      // the material batches and their meshes
#include "Client/Object/CCompoundObj.h"     // the object's wind (m_pEmissionDirection / m_forward)
#include "Client/Resource/MeshBlock.h"        // the skin records and the render vertex layout
#include "Client/Resource/Runtime/CRTSkeleton.h"      // the branch of a geometry
#include "Client/Resource/Runtime/CRTSocket.h"        // the bone matrices
#include <d3dx9math.h>        // D3DXVec3Transform
#include <stdlib.h>           // rand
#include <math.h>             // sqrt

// The fixed step of the integration (seconds squared scale of the force).
static const float CLOTH_FORCE_SCALE = 0.0004f;
// A link is relaxed only when it is stretched by at least this much.
static const float CLOTH_LINK_TOLERANCE = 0.0099999998f;
// At most this many relaxation passes per step.
static const int CLOTH_RELAX_PASSES = 7;

// 0xC0D010
void SimulateClothStep(CRTMeshDynamic* pMesh, const float* pfWind, float fWindStrength)
{
    const CPrimMesh* pPrim = pMesh->m_primitive;

    // The wind strength is clamped to [0.2, 1] and scaled by 900 (a non-positive one is kept as is).
    if (fWindStrength > 0.0f)
    {
        if (fWindStrength < 0.2f)
            fWindStrength = 0.2f * 900.0f;
        else if (fWindStrength < 1.0f)
            fWindStrength = fWindStrength * 900.0f;
        else
            fWindStrength = 1.0f * 900.0f;
    }

    // Integrate: the particle states run in parallel with the particle definitions.
    LVector<CPrimMesh::Elem24>::Type::iterator itParticle = pMesh->m_dynVertices.begin();
    for (LVector<CPrimMesh::Elem8>::Type::const_iterator itDef = pPrim->m_vec8.begin();
         itDef != pPrim->m_vec8.end(); ++itDef, ++itParticle)
    {
        if (itDef->pinned == 1)
            continue;

        float force[3];
        force[0] = 0.0f;
        force[1] = (pPrim->m_gravityWeightScale * itDef->weight + 1.0f) * (pPrim->m_gravity * -5.0f);
        force[2] = 0.0f;
        if (!(rand() % pPrim->m_windChance))
        {
            const float fWind  = fWindStrength + 100.0f;
            const float fScale = pPrim->m_windWeightScale * itDef->weight + 1.0f;
            force[0] += pfWind[0] * fWind * fScale;
            force[1] += pfWind[1] * fWind * fScale;
            force[2] += pfWind[2] * fWind * fScale;
        }

        CPrimMesh::Elem24& particle = *itParticle;
        for (int axis = 0; axis < 3; ++axis)
        {
            const float fVelocity = (particle.pos[axis] - particle.prevPos[axis]) * pPrim->m_friction;
            particle.prevPos[axis] = particle.pos[axis];
            particle.pos[axis] += fVelocity + force[axis] * CLOTH_FORCE_SCALE;
        }
    }

    // Relax the links in their stored order until none is stretched (or the pass limit).
    for (int nPass = 0; nPass < CLOTH_RELAX_PASSES; ++nPass)
    {
        BOOL bSettled = TRUE;
        for (LVector<int>::Type::const_iterator itOrder = pPrim->m_vec4.begin();
             itOrder != pPrim->m_vec4.end(); ++itOrder)
        {
            const CPrimMesh::Elem12& link = pPrim->m_vec12[*itOrder];
            const CPrimMesh::Elem8& defA = pPrim->m_vec8[link.particleA];
            const CPrimMesh::Elem8& defB = pPrim->m_vec8[link.particleB];
            CPrimMesh::Elem24& particleA = pMesh->m_dynVertices[link.particleA];
            CPrimMesh::Elem24& particleB = pMesh->m_dynVertices[link.particleB];

            float delta[3];
            delta[0] = particleB.pos[0] - particleA.pos[0];
            delta[1] = particleB.pos[1] - particleA.pos[1];
            delta[2] = particleB.pos[2] - particleA.pos[2];
            const float fLength  = (float)sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
            const float fStretch = fLength - link.restLength;
            if (fStretch < CLOTH_LINK_TOLERANCE)
                continue;

            bSettled = FALSE;
            const float fWeightSum = defB.weight + defA.weight;
            const float fShareA    = defA.weight / fWeightSum;
            const float fShareB    = defB.weight / fWeightSum;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float fCorrection = delta[axis] / fLength * fStretch;
                particleA.pos[axis] += fCorrection * fShareA;
                particleB.pos[axis] -= fCorrection * fShareB;
            }
        }
        if (bSettled)
            break;
    }
}

// 0xC0D610
void UpdateClothAndWriteVertices(int nSteps, CRTMeshDynamic* pMesh, BYTE* pVertices, int nStride,
                                 int /*nVertexCount*/, const float* pfWind, float fWindStrength)
{
    for (int nStep = nSteps; nStep > 0; --nStep)
        SimulateClothStep(pMesh, pfWind, fWindStrength);

    // m_field0C: the mesh's first vertex in the batch's vertex stream.
    BYTE* pVertex = pVertices + nStride * pMesh->m_field0C;
    LVector<CPrimMesh::Elem24>::Type::const_iterator itParticle = pMesh->m_dynVertices.begin();
    const LVector<CPrimMesh::Elem8>::Type& defs = pMesh->m_primitive->m_vec8;
    for (LVector<CPrimMesh::Elem8>::Type::const_iterator itDef = defs.begin(); itDef != defs.end();
         ++itDef, ++itParticle, pVertex += nStride)
    {
        float* pPosition = reinterpret_cast<float*>(pVertex);   // the position leads every vertex format
        pPosition[0] = itParticle->pos[0];
        pPosition[1] = itParticle->pos[1];
        pPosition[2] = itParticle->pos[2];
    }
}

// 0xC0D720
void UpdateAllClothInObject(int nSteps, CCompoundObj* pObject, LMap<DWORD, CRTGeometry*>::Type* pGeometries,
                            int /*nUnused*/, float fWindStrength)
{
    float objectWind[3];
    if (pObject->m_pEmissionDirection)
    {
        objectWind[0] = pObject->m_pEmissionDirection->x;
        objectWind[1] = pObject->m_pEmissionDirection->y;
        objectWind[2] = pObject->m_pEmissionDirection->z;
    }
    else
    {
        objectWind[0] = pObject->m_forward.x * -1.0f;
        objectWind[1] = pObject->m_forward.y * -1.0f;
        objectWind[2] = -1.0f * pObject->m_forward.z;
    }

    for (LMap<DWORD, CRTGeometry*>::Type::iterator itGeometry = pGeometries->begin();
         itGeometry != pGeometries->end(); ++itGeometry)
    {
        LVector<SCRTGeometryBatchElem*>::Type& batches = itGeometry->second->m_batches;
        for (LVector<SCRTGeometryBatchElem*>::Type::iterator itBatch = batches.begin(); itBatch != batches.end();
             ++itBatch)
        {
            SCRTGeometryBatchElem* pBatch = *itBatch;
            BYTE* pVertices = reinterpret_cast<BYTE*>(pBatch->vertexBuffer);
            const int nMeshes = (int)pBatch->meshes.size();
            for (int i = 0; i < nMeshes; ++i)
            {
                // A cloth mesh is always the dynamic runtime mesh.
                CRTMeshDynamic* pMesh = static_cast<CRTMeshDynamic*>(pBatch->meshes[i]);
                if (!pMesh->m_field10)
                    continue;
                CPrimMesh* pPrim = pMesh->m_primitive;
                if (pPrim->m_vec8.empty() || pPrim->m_vec12.empty())
                    continue;

                float wind[3];
                if (pPrim->m_bOwnWind)
                {
                    wind[0] = pPrim->m_windDir[0];
                    wind[1] = pPrim->m_windDir[1];
                    wind[2] = pPrim->m_windDir[2];
                }
                else
                {
                    wind[0] = objectWind[0];
                    wind[1] = objectWind[1];
                    wind[2] = objectWind[2];
                }
                // 0xC647A0 (inline): the batch vertex stride.
                UpdateClothAndWriteVertices(nSteps, pMesh, pVertices, sizeof(SCRTGeometryCpuVertexElem),
                                            (int)pPrim->m_meshBlock.m_verts.size(), wind, fWindStrength);
            }
        }
    }
}

// The bone matrix a skinned vertex follows: the world matrix when the socket has one (flag 2), else
// the third pose matrix.
static const D3DXMATRIX* GetBoneBlendMatrix(CRTBranch* pBranch, BYTE byBone)
{
    // BUG(CL-2059): an index past the branch's sockets yields NULL, which is then dereferenced.
    CRTSocket* pBone = (byBone < pBranch->m_sockets.size()) ? pBranch->m_sockets[byBone] : NULL;
    if (pBone->m_flags & 2)
        return pBone->m_pWorldMatrix;
    return &pBone->m_pPose[2];
}

// 0xC52270
void BlendBoneVertexPositions(CRTMeshDynamic* pMesh, MeshBlock* pBlock, MeshBlockVertex* pVertices,
                              CRTBranch* pBranch, BOOL bPinnedOnly)
{
    const CPrimMesh* pPrim = pMesh->m_primitive;
    // m_field08: the block's first vertex in the batch's vertex stream.
    MeshBlockVertex* pVertex = pVertices + pBlock->m_field08;
    LVector<CPrimMesh::Elem44>::Type::const_iterator itSource = pPrim->m_vec44.begin();
    LVector<MeshBlockSkin>::Type::const_iterator itSkin = pBlock->m_skin.begin();
    LVector<CPrimMesh::Elem24>::Type::iterator itParticle = pMesh->m_dynVertices.begin();

    for (LVector<CPrimMesh::Elem8>::Type::const_iterator itDef = pPrim->m_vec8.begin(); itDef != pPrim->m_vec8.end();
         ++itDef, ++itSource, ++itSkin, ++itParticle, ++pVertex)
    {
        if (bPinnedOnly && !itDef->pinned)
            continue;
        const BYTE byBone0 = (BYTE)itSkin->bone[0];
        if (byBone0 == 0xFF)
            continue;

        const D3DXVECTOR3& srcPos    = *reinterpret_cast<const D3DXVECTOR3*>(itSource->pos);
        const D3DXVECTOR3& srcNormal = *reinterpret_cast<const D3DXVECTOR3*>(itSource->normal);
        D3DXVECTOR4 transformed;

        // The first influence: weight0. The normal goes through the same transform minus the translation.
        const D3DXMATRIX* pMatrix = GetBoneBlendMatrix(pBranch, byBone0);
        const float fWeight0 = itSkin->weight0;
        D3DXVec3Transform(&transformed, &srcPos, pMatrix);
        D3DXVECTOR3 pos(transformed.x * fWeight0, transformed.y * fWeight0, transformed.z * fWeight0);
        D3DXVec3Transform(&transformed, &srcNormal, pMatrix);
        D3DXVECTOR3 normal((transformed.x - pMatrix->_41) * fWeight0, (transformed.y - pMatrix->_42) * fWeight0,
                           (transformed.z - pMatrix->_43) * fWeight0);

        // The second influence (when present): 1 - weight0.
        const BYTE byBone1 = (BYTE)itSkin->bone[1];
        if (byBone1 != 0xFF)
        {
            pMatrix = GetBoneBlendMatrix(pBranch, byBone1);
            const float fWeight1 = 1.0f - itSkin->weight0;
            D3DXVec3Transform(&transformed, &srcPos, pMatrix);
            pos.x += transformed.x * fWeight1;
            pos.y += transformed.y * fWeight1;
            pos.z += transformed.z * fWeight1;
            D3DXVec3Transform(&transformed, &srcNormal, pMatrix);
            normal.x += (transformed.x - pMatrix->_41) * fWeight1;
            normal.y += (transformed.y - pMatrix->_42) * fWeight1;
            normal.z += (transformed.z - pMatrix->_43) * fWeight1;
        }

        pVertex->pos[0]    = pos.x;
        pVertex->pos[1]    = pos.y;
        pVertex->pos[2]    = pos.z;
        pVertex->normal[0] = normal.x;
        pVertex->normal[1] = normal.y;
        pVertex->normal[2] = normal.z;
        itParticle->pos[0] = pos.x;
        itParticle->pos[1] = pos.y;
        itParticle->pos[2] = pos.z;
    }
}

// 0xC526E0
void UpdateMeshBlendedVertices(CCompoundObj* pObject, BOOL bPinnedOnly)
{
    CRTSkeleton* pSkeleton = pObject->m_pSkeleton;
    LMap<DWORD, CRTGeometry*>::Type* pGeometries =
        static_cast<LMap<DWORD, CRTGeometry*>::Type*>(pObject->GetGeometryStorage());

    for (LMap<DWORD, CRTGeometry*>::Type::iterator itGeometry = pGeometries->begin();
         itGeometry != pGeometries->end(); ++itGeometry)
    {
        LVector<SCRTGeometryBatchElem*>::Type& batches = itGeometry->second->m_batches;
        if (batches.empty())
            continue;

        CRTBranch* pBranch = pSkeleton->FindBranch((int)itGeometry->first);
        if (!pBranch)
            pBranch = pSkeleton->GetPrimaryBranch();

        for (LVector<SCRTGeometryBatchElem*>::Type::iterator itBatch = batches.begin(); itBatch != batches.end();
             ++itBatch)
        {
            SCRTGeometryBatchElem* pBatch = *itBatch;
            // The batch's CPU vertices are the 32-byte render vertex layout.
            MeshBlockVertex* pVertices = reinterpret_cast<MeshBlockVertex*>(pBatch->vertexBuffer);
            const int nMeshes = (int)pBatch->meshes.size();
            for (int i = 0; i < nMeshes; ++i)
            {
                CRTMeshDynamic* pMesh = static_cast<CRTMeshDynamic*>(pBatch->meshes[i]);
                if (!pMesh->m_field10)
                    continue;
                CPrimMesh* pPrim = pMesh->m_primitive;
                if (pPrim->m_meshBlock.m_state == 2)   // the skin weights are built
                    BlendBoneVertexPositions(pMesh, &pPrim->m_meshBlock, pVertices, pBranch, bPinnedOnly);
            }
        }
    }
}
