#pragma once

// SAtmosphere: SWorld's sky at SWorld+0x2A43 (no RTTI, the name is ours; the functions are anonymous
// in the index): a geodesic sphere of radius 20000 split into the sky dome (the vertices with y >= 0,
// coloured per frame from the environment) and the horizon band (y <= 2207, black under the horizon),
// 3000 stars on the dome, and the cloud plane (5 x 5 vertices at height 20000). The device buffers are
// made by CreateGfxBuffers (SWorld::OnDeviceCreated) and released by ReleaseGfxBuffers
// (SWorld::OnDeviceDeleted); SWorld's sky / cloud draws (F5) call RenderSky / RenderClouds.
//
// sizeof 0x1C0: UpdateSkyColors' last member, the DWORD at +0x1BC, ends there (no function reads past
// it; SWorld's 13 bytes after it, +0x2C03 .. +0x2C0F, have no reader). Packed like SWorld.

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>                      // D3DXVECTOR3, D3DXMATRIX

#include "BSLib/PoolStl.h"                  // LVector
#include "gfx/gfxmainframe/ETime.h"         // CETime
#include "Landscape/MapEngine/SSkyTriangle.h"
#include "Landscape/MapEngine/SSkyVertex.h"

class IVBStatic;
class IIBStaticW;

#pragma pack(push, 1)

struct SAtmosphere
{
    enum
    {
        kStarCount          = 3000,
        kStarGroupCount     = 10,       // the first 10 groups of 100 stars twinkle (RenderSky)
        kStarGroupSize      = 100,
        kSubdivisionCount   = 4,        // the octahedron's triangles are split 4 times
        kCloudGridSide      = 5,        // the cloud plane's vertices per side
    };

    // 0xA40EF0 (SWorld's constructor): the star clock at 10 frames a second, the cloud matrix zeroed,
    // the geometry built (BuildSkyDomeGeometry). The device buffer pointers, the star alphas and the
    // last colours are not set (SWorld is a static object: they start zeroed).
    SAtmosphere();
    // 0xA3B130 (index DestroyStorage; SWorld's destructor): the members' own (the vectors, the clock).
    ~SAtmosphere();

    // 0xA3FC10 (4818 bytes; index BuildSkyDomeGeometry): the octahedron subdivided kSubdivisionCount
    // times (the new vertices on the unit sphere, shared through their "%f %f %f" text), scaled to
    // 20000; the dome (y >= 0) and the horizon band (y <= 2207) keep their vertices and the triangles
    // of the last subdivision whose vertices they keep; kStarCount stars at random points of the dome's
    // triangles above 5000.
    void BuildSkyDomeGeometry();
    // 0xA3DE90 (1671 bytes; index CreateGfxBuffers; SWorld::OnDeviceCreated): the static buffers of
    // the resource manager: the dome's positions and colours (two streams) and indices, the horizon
    // band's vertices (black under the horizon) and indices, the cloud plane and the stars. Nothing
    // without dome vertices.
    void CreateGfxBuffers();
    // 0xA39340 (index ReleaseGfxBuffers; SWorld::OnDeviceDeleted): the buffers back to the resource
    // manager (the pointers are kept).
    void ReleaseGfxBuffers();
    // 0xA3EB40 (1583 bytes; index UpdateSkyColors; SWorld::Draw): when the environment changed, the
    // dome's vertex colours again: the gradient from the horizon
    // colour to the top colour by height, towards the sun glow colour near the sun (within 80000 *
    // fSunGlowSize). TRUE when the colours were rebuilt.
    BOOL UpdateSkyColors(const D3DXVECTOR3* pHorizonColor, const D3DXVECTOR3* pTopColor,
                         const D3DXVECTOR3* pSunPosition, const D3DXVECTOR3* pSunColor,
                         const D3DXVECTOR3* pSunGlowColor, float fGradient, float fSunGlowSize,
                         D3DCOLOR dwFogColor);
    // 0xA39400 (index SetLightningIntensity; SWorld::UpdateEnvironment): the stars' intensity, clamped
    // to -1 .. 1.
    void SetStarIntensity(float fIntensity);
    // 0xA3F170 (1015 bytes; index RenderSky; SWorld 0xA192D0, F5): the dome (the sky vertex
    // declaration, two streams), then the stars while their intensity is over 0 (the first ten groups
    // with a random alpha on every tick of the star clock).
    void RenderSky();
    // 0xA3F570 (1289 bytes; index RenderClouds; SWorld 0xA19330, F5): the cloud plane in fog, tinted
    // by the sun glow colour at byAlpha, its texture scrolling with the tick count; then the horizon
    // band in the fog colour.
    void RenderClouds(BYTE byAlpha);

    DWORD                       m_dw000;                // +0x000 128 (constructor; no reader found)
    DWORD                       m_dw004;                // +0x004 64 (constructor; no reader found)
    D3DXVECTOR3                 m_vCenter;              // +0x008 0 (BuildSkyDomeGeometry; no reader found)
    LVector<D3DXVECTOR3>::Type  m_vecSphereVertices;    // +0x014 the geodesic sphere (unit, then 20000)
    LVector<D3DXVECTOR3>::Type  m_vecDomeVertices;      // +0x024 the sphere's vertices with y >= 0
    LVector<D3DCOLOR>::Type     m_vecDomeColors;        // +0x034 per dome vertex (UpdateSkyColors)
    LVector<SSkyVertex>::Type   m_vecHorizonVertices;   // +0x044 the sphere's vertices with y <= 2207
    LVector<SSkyVertex>::Type   m_vecStars;             // +0x054 kStarCount
    IVBStatic*                  m_pDomeVB;              // +0x064 D3DFVF_XYZ, 12 (stream 0)
    IVBStatic*                  m_pDomeColorVB;         // +0x068 D3DFVF_DIFFUSE, 4 (stream 1)
    IIBStaticW*                 m_pDomeIB;              // +0x06C
    IVBStatic*                  m_pHorizonVB;           // +0x070 D3DFVF_XYZ | D3DFVF_DIFFUSE, 16
    IIBStaticW*                 m_pHorizonIB;           // +0x074
    IVBStatic*                  m_pCloudVB;             // +0x078 D3DFVF_XYZ | D3DFVF_TEX1, 20, 25 vertices
    IIBStaticW*                 m_pCloudIB;             // +0x07C 96 indices
    IVBStatic*                  m_pStarVB;              // +0x080 D3DFVF_XYZ, 16
    CETime                      m_starTimer;            // +0x084 10 frames a second: the stars twinkle on its ticks
    DWORD                       m_adwStarAlpha[kStarGroupCount]; // +0x0E8 128 .. 255 per twinkling group
    D3DXMATRIX                  m_matCloudScroll;       // +0x110 zeroed; RenderClouds: _11 = _22 = 1, _31 the scroll
    LVector<SSkyTriangle>::Type m_vecDomeTriangles;     // +0x150
    LVector<SSkyTriangle>::Type m_vecHorizonTriangles;  // +0x160
    int                         m_nSubdividedTriangles; // +0x170 BuildSkyDomeGeometry: the triangles before the last subdivision's
    D3DXVECTOR3                 m_vLastSunPosition;     // +0x174 UpdateSkyColors' last arguments
    D3DXVECTOR3                 m_vLastSunColor;        // +0x180
    D3DXVECTOR3                 m_vLastSunGlowColor;    // +0x18C (RenderClouds tints the clouds with it)
    D3DXVECTOR3                 m_vLastHorizonColor;    // +0x198
    D3DXVECTOR3                 m_vLastTopColor;        // +0x1A4
    float                       m_fGradientScale;       // +0x1B0 fGradient * 0.5
    float                       m_fStarIntensity;       // +0x1B4 0 (constructor); SetStarIntensity
    float                       m_fLastSunGlowSize;     // +0x1B8
    D3DCOLOR                    m_dwLastFogColor;       // +0x1BC (RenderClouds: the horizon band's colour)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SAtmosphere, m_dw000)                 == 0x000);
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_dw004)                 == 0x004);
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vCenter)               == 0x008);
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecSphereVertices)     == 0x014);
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecDomeVertices) == (sizeof(void*) == 8 ? 44 : 0x024));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecDomeColors) == (sizeof(void*) == 8 ? 68 : 0x034));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecHorizonVertices) == (sizeof(void*) == 8 ? 92 : 0x044));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecStars) == (sizeof(void*) == 8 ? 116 : 0x054));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pDomeVB) == (sizeof(void*) == 8 ? 140 : 0x064));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pDomeColorVB) == (sizeof(void*) == 8 ? 148 : 0x068));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pDomeIB) == (sizeof(void*) == 8 ? 156 : 0x06C));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pHorizonVB) == (sizeof(void*) == 8 ? 164 : 0x070));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pHorizonIB) == (sizeof(void*) == 8 ? 172 : 0x074));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pCloudVB) == (sizeof(void*) == 8 ? 180 : 0x078));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pCloudIB) == (sizeof(void*) == 8 ? 188 : 0x07C));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_pStarVB) == (sizeof(void*) == 8 ? 196 : 0x080));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_starTimer) == (sizeof(void*) == 8 ? 204 : 0x084));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_adwStarAlpha) == (sizeof(void*) == 8 ? 316 : 0x0E8));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_matCloudScroll) == (sizeof(void*) == 8 ? 356 : 0x110));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecDomeTriangles) == (sizeof(void*) == 8 ? 420 : 0x150));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vecHorizonTriangles) == (sizeof(void*) == 8 ? 444 : 0x160));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_nSubdividedTriangles) == (sizeof(void*) == 8 ? 468 : 0x170));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vLastSunPosition) == (sizeof(void*) == 8 ? 472 : 0x174));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vLastSunColor) == (sizeof(void*) == 8 ? 484 : 0x180));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vLastSunGlowColor) == (sizeof(void*) == 8 ? 496 : 0x18C));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vLastHorizonColor) == (sizeof(void*) == 8 ? 508 : 0x198));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_vLastTopColor) == (sizeof(void*) == 8 ? 520 : 0x1A4));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_fGradientScale) == (sizeof(void*) == 8 ? 532 : 0x1B0));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_fStarIntensity) == (sizeof(void*) == 8 ? 536 : 0x1B4));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_fLastSunGlowSize) == (sizeof(void*) == 8 ? 540 : 0x1B8));
C_ASSERT(FIELD_OFFSET(SAtmosphere, m_dwLastFogColor) == (sizeof(void*) == 8 ? 544 : 0x1BC));
C_ASSERT(sizeof(SAtmosphere) == (sizeof(void*) == 8 ? 548 : 0x1C0));
