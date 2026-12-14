#pragma once

// SDecalProjector: the box a decal is projected through (a 0x88-byte stack local of
// SWorld::CreateProjectedShadow 0x9F2C20; no RTTI, the name is ours; DynamicShadow.cpp). Build
// (0x9F6040) makes its six planes from the decal's centre, its projection axis and its u axis, clips
// the triangles of a terrain mesh that face the axis into the decal (ClipMesh 0x9F5DC0, ClipPolygon
// 0x9F5CD0, AppendTriangleFan 0x9F5630), then gives every vertex its planar texture coordinates.

#include <windows.h>
#include <d3dx9math.h>  // D3DXVECTOR3 / D3DXPLANE

struct SDecalObj2;
struct SDecalVertex;

struct SDecalProjector
{
    enum
    {
        kPlaneCount         = 6,
        kMaxPolygonVertices = 9,    // a triangle clipped by six planes
    };

    // 0x9F6040: the box around *pOrigin: fWidth along *pAxisU, the cross of *pAxis and *pAxisU fHeight
    // across, fDepth either way along *pAxis; pDecal gets the triangles of pMesh in it (its counts reset
    // first) with u / v = the position along the u / v axis / size + 0.5.
    void Build(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pAxis, const D3DXVECTOR3* pAxisU, float fWidth,
               float fHeight, float fDepth, SDecalObj2* pDecal, const SDecalObj2* pMesh);
    // 0x9F5DC0: the triangles of pMesh whose normal leans towards vAxis (more than a quarter of its
    // length) clipped to the box and appended to the decal, until it is full.
    void ClipMesh(const SDecalObj2* pMesh);
    // 0x9F5CD0: the polygon (nCount positions / attributes) clipped by the six planes (0, 1, 2, 3, 5,
    // 4) into pvOutPosition / pvOutAttribute (both may be the input); the vertices left (0: none).
    int  ClipPolygon(int nCount, const D3DXVECTOR3* pvPosition, const D3DXVECTOR3* pvAttribute,
                     D3DXVECTOR3* pvOutPosition, D3DXVECTOR3* pvOutAttribute);
    // 0x9F5630: the polygon appended to the decal as a fan; false (nothing appended) when the decal's
    // 256 vertices would be reached.
    bool AppendTriangleFan(int nCount, const D3DXVECTOR3* pvPosition, const D3DXVECTOR3* pvAttribute);

    BYTE            ab00[8];                // +0x00 (not written)
    D3DXVECTOR3     vOrigin;                // +0x08
    D3DXVECTOR3     vAxis;                  // +0x14 the projection axis (up)
    D3DXPLANE       aPlane[kPlaneCount];    // +0x20 inside: a * x + b * y + c * z + d >= 0 (+u, -u, +v, -v, -axis, +axis)
    SDecalObj2*     pDecal;                 // +0x80
    SDecalVertex*   pVertices;              // +0x84 pDecal->aVertex
};

C_ASSERT(FIELD_OFFSET(SDecalProjector, vOrigin)   == 0x08);
C_ASSERT(FIELD_OFFSET(SDecalProjector, vAxis)     == 0x14);
C_ASSERT(FIELD_OFFSET(SDecalProjector, aPlane)    == 0x20);
C_ASSERT(FIELD_OFFSET(SDecalProjector, pDecal)    == 0x80);
C_ASSERT(FIELD_OFFSET(SDecalProjector, pVertices) == (sizeof(void*) == 8 ? 136 : 0x84));
C_ASSERT(sizeof(SDecalProjector) == (sizeof(void*) == 8 ? 144 : 0x88));
