#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3, D3DXMATRIX
#include "SOrientedBox.h"

class CFrustum;   // slot 9 forwards to the concrete frustum copy

// IFrustum (RTTI .?AVIFrustum@@, vftable 0xE0AC70, 10 slots). Abstract interface with no data members
// (sizeof 4, vptr only); slot 0 is the virtual destructor, slots 1..9 are pure virtual. The sole
// implementation is CFrustum. The original out-of-line ctor/dtor only store the vptr; this port uses
// an inline trivial destructor (the base sub-object of CFrustum).
class IFrustum
{
public:
    virtual ~IFrustum() {}   // slot 0

    // slot 1: rebuild the six planes and eight corners from a projection and view matrix (an optional
    // far-plane override re-derives the projection). Returns success.
    virtual bool UpdateFromMatrices(const D3DXMATRIX* pProj, const D3DXMATRIX* pView, float fFarOverride) = 0;
    // slot 2: whether the point lies inside all six planes.
    virtual bool ContainsPoint(const D3DXVECTOR3* pt) = 0;
    // slot 3: whether a cube centered at `center` with the given half-extent intersects the frustum.
    virtual bool IntersectsCube(const D3DXVECTOR3* center, float halfExtent) = 0;
    // slot 4: whether a box centered at `center` with per-axis half-extents intersects the frustum.
    virtual bool IntersectsCenteredBox(const D3DXVECTOR3* center, const D3DXVECTOR3* halfExtents) = 0;
    // slot 5: conservative test of an axis-aligned box {min.xyz, max.xyz} against the frustum.
    virtual bool IntersectsAxisAlignedBox(const float aabb[6]) = 0;
    // slot 6: exact test of an axis-aligned box {min.xyz, max.xyz} against the frustum.
    virtual bool IntersectsAxisAlignedBoxExact(const float aabb[6]) = 0;
    // slot 7: whether the sphere intersects the frustum (planes are normalized).
    virtual bool IntersectsSphere(const D3DXVECTOR3* center, float radius) = 0;
    // slot 8: conservative test of an oriented box (its eight corners) against the frustum.
    virtual bool IntersectsOrientedBox(const SOrientedBox* box) = 0;
    // slot 9: copy the frustum state from another (CFrustum forwards this to its CopyFrom, slot 10).
    virtual void Update(const CFrustum* src, BOOL copyDebug) = 0;
};
