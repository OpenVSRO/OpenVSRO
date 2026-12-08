#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LMap

// The objengine cloth simulation (free __cdecl functions, no class). A cloth mesh is a CRTMeshDynamic
// whose primitive (CPrimMesh) carries cloth data: one particle definition per vertex (m_vec8: weight,
// pinned), the links (m_vec12: two particle indices and a rest length, relaxed in the m_vec4 order)
// and the physics block (+0x100: own wind, gravity, damping, wind chance). The particle state (current
// and previous position, Verlet integration) is the mesh's m_dynVertices.

class CRTMeshDynamic;
class CRTGeometry;
class CCompoundObj;
class CRTBranch;
class MeshBlock;
struct MeshBlockVertex;

// 0xC0D010: one simulation step of a cloth mesh: integrate every free particle under gravity and, with
// a 1/m_windChance chance each, the wind pfWind scaled by fWindStrength; then relax the links (at most
// seven passes, earlier when no link is stretched by 0.01 or more).
void SimulateClothStep(CRTMeshDynamic* pMesh, const float* pfWind, float fWindStrength);

// 0xC0D610: run nSteps simulation steps, then write each particle position into the vertex stream
// pVertices (stride nStride) from the mesh's first vertex on. nVertexCount is not used.
void UpdateClothAndWriteVertices(int nSteps, CRTMeshDynamic* pMesh, BYTE* pVertices, int nStride,
                                 int nVertexCount, const float* pfWind, float fWindStrength);

// 0xC0D720: update every enabled cloth mesh of every material batch of the object's geometries. The
// wind is the object's emission direction when it has one, else its reversed forward vector; a cloth
// primitive with its own wind uses that instead. nUnused is not read (the caller passes 0).
void UpdateAllClothInObject(int nSteps, CCompoundObj* pObject, LMap<DWORD, CRTGeometry*>::Type* pGeometries,
                            int nUnused, float fWindStrength);

// 0xC52270: place the cloth particles of pMesh on the skeleton: each particle's source vertex (position
// and normal) is blended over its two bone influences (pBlock's skin records, bones of pBranch) and
// written into the vertex stream pVertices (from the block's first vertex) and into the particle's
// current position. bPinnedOnly: only the pinned particles follow the bones (the others simulate).
void BlendBoneVertexPositions(CRTMeshDynamic* pMesh, MeshBlock* pBlock, MeshBlockVertex* pVertices,
                              CRTBranch* pBranch, BOOL bPinnedOnly);

// 0xC526E0: BlendBoneVertexPositions for every enabled, skin-bound mesh of every material batch of the
// object's geometries, against the skeleton branch registered under the geometry's key (else the
// primary branch).
void UpdateMeshBlendedVertices(CCompoundObj* pObject, BOOL bPinnedOnly);
