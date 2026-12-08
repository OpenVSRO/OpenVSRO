#pragma once

#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3

// SOrientedBox - the argument of IFrustum::IntersectsOrientedBox. A leading AABB (min, max) followed by
// the eight corners of the box. The frustum test reads only the corners; the map objects keep one as
// their world bounds (SIsBig +0x63, SMapDungeon +0x67: the AABB written, then ComputeCorners), which
// pins the size: 0x78 (SIsBig ends at 0x63 + 0x78 = 219).
struct SOrientedBox
{
    // 0xBBEF30 (index ComputeBoxCorners): the eight corners of the AABB (corner i takes x from vMax when
    // bit 0 is set, y with bit 1, z with bit 2).
    void ComputeCorners();

    // The AABB as the six floats IFrustum::IntersectsAxisAlignedBox takes (min.xyz, max.xyz).
    const float* GetAabb() const { return &vMin.x; }

    D3DXVECTOR3 vMin;        // +0x00
    D3DXVECTOR3 vMax;        // +0x0C
    D3DXVECTOR3 corners[8];  // +0x18 eight world-space corners
};

C_ASSERT(offsetof(SOrientedBox, vMax)    == 0x0C);
C_ASSERT(offsetof(SOrientedBox, corners) == 0x18);
C_ASSERT(sizeof(SOrientedBox) == 0x78);
