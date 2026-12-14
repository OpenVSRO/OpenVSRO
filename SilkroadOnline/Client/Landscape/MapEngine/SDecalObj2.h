#pragma once

// SDecalObj2: one decal (a projected shadow / mark on the terrain) of SWorld. No RTTI of its own; the
// name is the CMemPool's template argument (CMemPool<"MAP005", SDecalObj2, 500, 1> at SWorld+0x25C7);
// the decals in use are on SWorld::m_listDecals. sizeof 7768: the pool's object size. Packed like
// SWorld (Map.cpp builds under #pragma pack(1)); the destructor is trivial (the pool only checks and
// poisons the object).
//
// Known from the F2 .. F4 functions: SWorld::SetCurrentRegion (0xA178B0) moves the vertices by the
// region shift, SWorld::UpdateWorld (0xA2CF60) counts nTimeLeft down, SWorld::ResetWorldCaches
// (0xA26A30) gives the texture name to the texture cache's release and the decal back to the pool,
// SWorld::RenderTerrainPasses (0xA1FDB0) draws it (fading in over nFadeIn, out over the last 1020 ms).
// SWorld::CreateProjectedShadow (slot 26, 0x9F2C20) makes one: the terrain triangles under it clipped
// to its box (SDecalProjector). The constructor is inline (the pool's New and the stack mesh of
// CreateProjectedShadow). SWorld::RenderProjectedShadow (slot 22) reads the texture-coordinate transform
// of the decal its caller passes.

#include <windows.h>
#include <d3d9.h>
#include "BSLib/PoolStl.h"   // LString
#include <d3dx9math.h>   // D3DXVECTOR3
#include "SDecalVertex.h"

#pragma pack(push, 1)

struct SDecalObj2
{
    enum
    {
        kMaxVertices    = 256,
        kMaxIndices     = 768,
        kFadeOutTime    = 1020,     // ms: the alpha falls with nTimeLeft below it
    };

    // (Inline; the pool's New and CreateProjectedShadow's stack mesh): the transform flags, the fade-in
    // and the triangle / vertex counts cleared, the rest left as it is.
    SDecalObj2()
        : nFadeIn(0), bUVTransform(FALSE), bFlipU(FALSE), bLit(FALSE), nTriangleCount(0), nVertexCount(0)
    {
    }

    // 0x9EDD70 (decal in ecx): mirror the texture horizontally (u = 1 - u of every vertex); the right
    // footprint of CICharactor's footsteps.
    void MirrorU()
    {
        for (UINT i = 0; i < nVertexCount; ++i)
            aVertex[i].fU = 1.0f - aVertex[i].fU;
    }

    const LString*      pstrTexture;            // +0x0000 the texture name (SWorld::m_pfnReleaseTexture)
    IDirect3DTexture9*  pTexture;               // +0x0004 the texture of the name
    DWORD               nFadeIn;                // +0x0008 ms: the alpha rises over the first nFadeIn of nLifeTime (0: none)
    int                 nTimeLeft;              // +0x000C ms; SWorld::UpdateWorld counts it down and frees the decal at 0
    int                 nLifeTime;              // +0x0010 ms: nTimeLeft at the start
    D3DXVECTOR3         vPosition;              // +0x0014 CreateProjectedShadow: the centre of the box
    float               fWidth;                 // +0x0020 along the direction fAngle
    float               fHeight;                // +0x0024 across it
    float               fAngle;                 // +0x0028 radians about y
    D3DCOLOR            dwColor;                // +0x002C the texture factor (its alpha the full alpha)
    DWORD               dw0030;                 // +0x0030 CreateProjectedShadow's last argument (no reader found)
    BOOL                bUVTransform;           // +0x0034 RenderProjectedShadow: u = u * fUScale + fUOffset, v likewise
    float               fUOffset;               // +0x0038
    float               fVOffset;               // +0x003C
    float               fUScale;                // +0x0040
    float               fVScale;                // +0x0044
    BOOL                bFlipU;                 // +0x0048 RenderProjectedShadow: u = 1 - u
    BOOL                bLit;                   // +0x004C the colour is the environment's ambient light (alpha kept)
    SDecalVertex        aVertex[kMaxVertices];  // +0x0050
    WORD                awIndex[kMaxIndices];   // +0x1850 triangle list
    UINT                nTriangleCount;         // +0x1E50 (0: not drawn)
    UINT                nVertexCount;           // +0x1E54
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SDecalObj2, pTexture) == (sizeof(void*) == 8 ? 8 : 0x0004));
C_ASSERT(FIELD_OFFSET(SDecalObj2, nFadeIn) == (sizeof(void*) == 8 ? 16 : 0x0008));
C_ASSERT(FIELD_OFFSET(SDecalObj2, nTimeLeft) == (sizeof(void*) == 8 ? 20 : 0x000C));
C_ASSERT(FIELD_OFFSET(SDecalObj2, nLifeTime) == (sizeof(void*) == 8 ? 24 : 0x0010));
C_ASSERT(FIELD_OFFSET(SDecalObj2, vPosition) == (sizeof(void*) == 8 ? 28 : 0x0014));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fWidth) == (sizeof(void*) == 8 ? 40 : 0x0020));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fHeight) == (sizeof(void*) == 8 ? 44 : 0x0024));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fAngle) == (sizeof(void*) == 8 ? 48 : 0x0028));
C_ASSERT(FIELD_OFFSET(SDecalObj2, dwColor) == (sizeof(void*) == 8 ? 52 : 0x002C));
C_ASSERT(FIELD_OFFSET(SDecalObj2, dw0030) == (sizeof(void*) == 8 ? 56 : 0x0030));
C_ASSERT(FIELD_OFFSET(SDecalObj2, bUVTransform) == (sizeof(void*) == 8 ? 60 : 0x0034));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fUOffset) == (sizeof(void*) == 8 ? 64 : 0x0038));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fVOffset) == (sizeof(void*) == 8 ? 68 : 0x003C));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fUScale) == (sizeof(void*) == 8 ? 72 : 0x0040));
C_ASSERT(FIELD_OFFSET(SDecalObj2, fVScale) == (sizeof(void*) == 8 ? 76 : 0x0044));
C_ASSERT(FIELD_OFFSET(SDecalObj2, bFlipU) == (sizeof(void*) == 8 ? 80 : 0x0048));
C_ASSERT(FIELD_OFFSET(SDecalObj2, bLit) == (sizeof(void*) == 8 ? 84 : 0x004C));
C_ASSERT(FIELD_OFFSET(SDecalObj2, aVertex) == (sizeof(void*) == 8 ? 88 : 0x0050));
C_ASSERT(FIELD_OFFSET(SDecalObj2, awIndex) == (sizeof(void*) == 8 ? 6232 : 0x1850));
C_ASSERT(FIELD_OFFSET(SDecalObj2, nTriangleCount) == (sizeof(void*) == 8 ? 7768 : 0x1E50));
C_ASSERT(FIELD_OFFSET(SDecalObj2, nVertexCount) == (sizeof(void*) == 8 ? 7772 : 0x1E54));
C_ASSERT(sizeof(SDecalObj2) == (sizeof(void*) == 8 ? 7776 : 7768));
