#pragma once

#include <windows.h>
#include <d3d9.h>                   // IDirect3DTexture9
#include <d3dx9math.h>              // D3DXMATRIX

#include "BSLib/PoolStl.h"          // LString, LVector
#include "CEFRenderSystem.h"        // SEFVertex
#include "Client/Graphics/Buffer/CIBDynamic.h"
#include "SEFResourceCaches.h"

class CEFMesh;
class CPrimAnimation;
class CVertexShader;
class Matrix;
class Vector;

// The globals and free functions of the EasyFx library's EASYFXLIB\EFGlobal.cpp (0xCB0E90 .. 0xCB8810;
// names ours): the resource caches by file name, the camera matrices of the frame and the geometry
// buffers of the effect renderer (CEFRenderSystem).

// 0x01119ED0: the texture / mesh / animation caches.
extern SEFResourceCaches g_EFResourceCaches;

// 0xCB8770 / 0xCB87C0 / 0xCB8810: the cached resource of that file name with one more reference (NULL
// for an empty name, or when it cannot be loaded); the name is remembered for the value
// (GetEF*Name).
IDirect3DTexture9* AcquireEFTextureByName(const LString& name);
CEFMesh*           AcquireEFMeshByName(const LString& name);
CPrimAnimation*    AcquireEFAnimationByName(const LString& name);

// 0xCB7180 / 0xCB7210 / 0xCB72A0: one reference of a value acquired above less (nothing for NULL or a
// value of no cache); a value left without references is retired in its cache.
void ReleaseEFTexture(IDirect3DTexture9* pTexture);
void ReleaseEFMesh(CEFMesh* pMesh);
void ReleaseEFAnimation(CPrimAnimation* pAnimation);

// 0xCB39E0 / 0xCB3A50 / 0xCB3AC0: the file name of an acquired value into name (untouched for NULL or
// an unknown value).
void GetEFTextureName(IDirect3DTexture9* pTexture, LString& name);
void GetEFMeshName(CEFMesh* pMesh, LString& name);
void GetEFAnimationName(CPrimAnimation* pAnimation, LString& name);

// The camera matrices of the frame (CEFSystem::SetViewMatrix / SetProjectionMatrix).
extern D3DXMATRIX g_matEFBillboard;             // 0xEDBDE8 the inverse view rotation (camera-facing view mode)
extern D3DXMATRIX g_matEFBillboardUp;           // 0xEDBE28 the same with the world up axis kept (upright view mode)
extern D3DXMATRIX g_matEFView;                  // 0xEDBE68
extern D3DXMATRIX g_matEFProjection;            // 0xEDBEA8
extern D3DXMATRIX g_matEFViewProjection;        // 0xEDBEE8
extern D3DXMATRIX g_matEFInvViewProjection;     // 0xEDBF28

// 0xCB0EE0: the matrices derived from g_matEFView / g_matEFProjection (view-projection and its inverse,
// the billboard orientations).
void UpdateEFViewMatrices();

// The dynamic index buffer of the effect renderer (0xEDBF68; its vertices stream through the client's
// shared dynamic vertex buffer g_DynamicVB) and the CPU staging copies of the queued geometry.
extern CIBDynamic<WORD>          g_EFDynamicIB;            // 0xEDBF68
extern LVector<WORD>::Type       g_EFStagingIndices;       // 0x1119F48
extern LVector<SEFVertex>::Type  g_EFStagingVertices;      // 0x1119F98

// 0x01119EB0: the particle vertex shader ("shader\vstech_p11.c", technique VS_PARTICLE). Its creator
// (0xCB4FF0) is never called, so it stays NULL; CEFSystem::Shutdown releases it.
extern CVertexShader* g_pEFParticleShader;

// 0xCB7140: size the staging buffers for one batch (25000 entries in controller mode, else 2500).
void AllocateEFStagingBuffers();
// 0xCB1740: the dynamic buffers on a (re)created device: 0x100000 indices, 0xAAAA vertices.
void CreateEFDeviceObjects();
// 0xCB0F60: release them on a lost device.
void ReleaseEFDeviceObjects();

// 0xCB1790: the translation of the animation's first track (the root bone) at nCount evenly spaced
// times over its duration into the first nCount positions (the set is loaded first; nothing when the
// duration is 0).
void SampleAnimationPositions(CPrimAnimation* pAnimation, LVector<Vector>::Type* pPositions, int nCount);
// 0xCB7330: the same samples as rotation matrices (the root track's quaternion; the translation row
// is zeroed).
void BuildAnimationSampleMatrices(CPrimAnimation* pAnimation, LVector<Matrix>::Type* pMatrices, int nCount);
