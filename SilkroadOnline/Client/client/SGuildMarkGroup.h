#pragma once

#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LVector
#include "SMapQuad.h"
#include "SGuildMarkIcon.h"

struct IDirect3DTexture9;

// SGuildMarkGroup (0xA0; constructor 0x61A8E0, destructor 0x61E9E0): the guild mark of a fortress
// on the world map (CNIFWorldMap +0x229DC, built by LoadGuildMarks 0x622750): a frame picture
// ("fort_worldmap_iconbox1/2.ddj" by the emblem count) with up to two guild emblems in it (the
// occupying guild's and its union's). No RTTI; name ours.
struct SGuildMarkGroup
{
    enum
    {
        MAX_ICONS = 2,
    };

    // 0x61A8E0: the empty icon list, then Init.
    SGuildMarkGroup();
    // 0x61E9E0: ReleaseTextures, then the icon list.
    ~SGuildMarkGroup();

    // 0x616CB0: no frame texture yet, the frame quad cleared to depth 1.0 / rhw 0.1 with the full
    // texture; the two frame pictures loaded.
    void Init();
    // 0x61A940: the frame pictures released by name; the icons freed (the list keeps its pointers).
    void ReleaseTextures();
    // 0x61EA60: one more emblem pEmblem (at most MAX_ICONS, else an assertion): the frame picture of
    // the new count centred over ptScreen, the emblems in a row inside it.
    void AddGuildMark(IDirect3DTexture9* pEmblem);
    // 0x61ED00: the frame, then every emblem.
    void Draw();
    // 0x61ACC0: the frame and the emblems move by *pDelta.
    void OffsetPosition(const POINT* pDelta);
    // 0x61ADD0: the frame centred over ptMap in the map view whose top left is (pViewport->left,
    // pViewport->top); the emblems in a row inside it (6 pixels in).
    void UpdateFramePosition(const RECT* pViewport);

    // --- inline accessors of the original ---
    void   SetScreenPosition(const POINT* pPoint)  { ptScreen = *pPoint; }                // 0x60FC60
    void   SetMapPosition(const POINT* pPoint)     { ptMap = *pPoint; }                   // 0x60FC80
    POINT* GetMapPosition()                        { return &ptMap; }                     // 0x60FCA0
    void   SetRegionId(WORD wRegionId)             { wRegion = wRegionId; }               // 0x60FCB0
    void   SetWorldPosition(float x, float y, float z)                                    // 0x60FCC0
    {
        vWorldPos.x = x;
        vWorldPos.y = y;
        vWorldPos.z = z;
    }

    POINT                               ptScreen;       // +0x00 the top centre of the frame
    IDirect3DTexture9*                  pFrameTex;      // +0x08 the frame drawn (apFrameTex[icon count - 1])
    IDirect3DTexture9*                  apFrameTex[MAX_ICONS];   // +0x0C iconbox1 / iconbox2
    SMapQuad                            frameQuad;      // +0x14
    POINT                               ptMap;          // +0x74 the position on the map picture
    WORD                                wRegion;        // +0x7C the fortress region
    WORD                                wPad7E;
    D3DXVECTOR3                         vWorldPos;      // +0x80
    DWORD                               dw8C;           // +0x8C
    LVector<SGuildMarkIcon*>::Type      vecIcons;       // +0x90 the emblems (owned)

private:
    SGuildMarkGroup(const SGuildMarkGroup&);              // not defined
    SGuildMarkGroup& operator=(const SGuildMarkGroup&);   // not defined
};

C_ASSERT(offsetof(SGuildMarkGroup, pFrameTex)  == 0x08);
C_ASSERT(offsetof(SGuildMarkGroup, frameQuad) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SGuildMarkGroup, ptMap) == (sizeof(void*) == 8 ? 128 : 0x74));
C_ASSERT(offsetof(SGuildMarkGroup, wRegion) == (sizeof(void*) == 8 ? 136 : 0x7C));
C_ASSERT(offsetof(SGuildMarkGroup, vWorldPos) == (sizeof(void*) == 8 ? 140 : 0x80));
C_ASSERT(offsetof(SGuildMarkGroup, vecIcons) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(sizeof(SGuildMarkGroup) == (sizeof(void*) == 8 ? 184 : 0xA0));
