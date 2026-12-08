#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

// The result of a segment test against model geometry (SWorld::IntersectVisibleWorld -> CRTDunBlock /
// CCompoundObj -> CResObject::IntersectSegment -> CPrimMesh::FindSegmentHit44 / 52): the hit nearest to
// the segment start and its distance from it.
struct SSegmentHit
{
    // 0xBBDF60: only the two trailing words are cleared; the point stays unset until a hit.
    SSegmentHit()
        : field0C(0), distance(0.0f)
    {
    }

    D3DXVECTOR3 point;      // +0x00  the hit nearest to the segment start
    DWORD       field0C;    // +0x0C  cleared by the ctor, not read
    float       distance;   // +0x10  the mesh tests: -1 while nothing is hit, then the distance
};
C_ASSERT(offsetof(SSegmentHit, field0C) == 0x0C);
C_ASSERT(offsetof(SSegmentHit, distance) == 0x10);
C_ASSERT(sizeof(SSegmentHit) == 0x14);
