#pragma once

#include <windows.h>
#include <d3d9.h>                 // D3DCOLOR
#include <d3dx9math.h>            // D3DXVECTOR3, D3DXMATRIX
#include "BSLib/PoolStl.h"        // LString, LVector
#include "Client/Graphics/SSegmentHit.h"          // IntersectSegment's result

struct Vector3;
struct FogParameter;
struct SLight;
class CFrustum;

// IRTDunBlock (RTTI .?AVIRTDunBlock@@, vftable 0xE0E27C, 19 slots): the abstract interface of a dungeon
// render block (objengine\RTDunBlock.h). vptr only; every slot but the destructor is pure. Its one
// implementation is CRTDunBlock. The constructor (0xC66A20) and destructor (0xC676F0) only store the
// vftable.
class IRTDunBlock
{
public:
    IRTDunBlock() {}
    virtual ~IRTDunBlock() {}                                                                  // 0

    // The block's index into its dungeon's string lists A (the dungeon names) / B (the floor
    // labels).
    virtual int GetNameIndex() = 0;                                                            // 1
    virtual int GetFloorIndex() = 0;                                                           // 2
    // The block placed at a world position (the translation of its matrix).
    virtual void SetPosition(const Vector3* pPosition) = 0;                                    // 3
    // The block's models created from its resource (once); 0 on a failure.
    virtual int LoadRuntimeObjects() = 0;                                                      // 4
    virtual FogParameter* GetFogParameters() = 0;                                              // 5
    virtual D3DCOLOR GetAmbientColor() = 0;                                                    // 6
    // The block's fog model and its main model queued on the renderer.
    virtual void QueueRenderObjects() = 0;                                                     // 7
    // The per-frame update of the block and of its objects in the frustum (pFrustum may be NULL).
    virtual void Update(DWORD dwElapsed, CFrustum* pFrustum) = 0;                              // 8
    // The light nearest to a point; *pnIndex its index or -1 (pnIndex may be NULL).
    virtual SLight* FindNearestLight(const D3DXVECTOR3* pPosition, int* pnIndex) = 0;          // 9
    // The block's geometry hit by the segment pStart -> pEnd; *pHit the hit point.
    virtual BOOL IntersectSegment(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd,
                                  SSegmentHit* pHit) = 0;                                       // 10
    virtual const LString* GetName() = 0;                                                      // 11
    // The block's bounds (min.xyz, max.xyz).
    virtual const float* GetBounds() = 0;                                                      // 12
    // The block's rotation about Y; bRecomputeBounds also recomputes the bounds from its model.
    virtual void SetRotation(float fRotationY, BOOL bRecomputeBounds) = 0;                     // 13
    // The outline of the block's portal (four points per portal quad) and the portal id.
    virtual LVector<D3DXVECTOR3>::Type* GetPortalVertices() = 0;                               // 14
    virtual int GetPortalId() = 0;                                                             // 15
    virtual D3DXMATRIX* GetTransform() = 0;                                                    // 16
    virtual D3DXVECTOR3* GetPosition(D3DXVECTOR3* pOut) = 0;                                   // 17
    virtual float GetRotation() = 0;                                                           // 18
};
