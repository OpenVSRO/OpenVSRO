#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "SIFVertex.h"

// CIFBubbleFrame: the nine-patch frame CIFBubbleWindow embeds at +0x380 - four corner pieces and
// four edge pieces (eight pre-transformed quads) around a content area. No RTTI, no vtable; name
// ours. It is the frame part of CIFStretchWnd (+0x378..+0x7C3 there) as a separate object, compiled
// from its own copy of the code, plus three trailing dwords. sizeof 0x458 (CIFBubbleWindow 0x7D8 =
// CIFStatic 0x380 + 0x458). Constructor 0x62FBC0, destructor 0x62FD20.
//
// Not ported (dead in the original): the positioning UpdateGeometry 0x62F300 (its callers
// SetCenteredPosition 0x62F6C0 / SetPosition 0x62FB10 have no callers), the texture loaders
// SetCornerTextures 0x62FE20 / SetEdgeTextures 0x6300A0 (only the dead SetUniformCornerTexture
// 0x6304C0 / SetUniformEdgeTexture 0x6305D0 call them) and SetContentSize 0x62F600. So in the
// shipped client a bubble window's frame keeps no textures and zero-size pieces at (0, 0).
class CIFBubbleFrame
{
public:
    enum
    {
        CORNER_TOP_LEFT = 0, CORNER_TOP_RIGHT = 1, CORNER_BOTTOM_RIGHT = 2, CORNER_BOTTOM_LEFT = 3,
        EDGE_LEFT = 0, EDGE_TOP = 1, EDGE_RIGHT = 2, EDGE_BOTTOM = 3,
        PIECE_COUNT = 4,
    };

    // 0x62FBC0: empty pieces, depth 1.0 / rhw 0.1 on all 32 vertices, corner texture mode 0 and
    // edge texture mode 1.
    CIFBubbleFrame();
    // 0x62FD20: drop the textures and release the cached ones by name.
    ~CIFBubbleFrame();

    // 0x62ECB0 / 0x62ED10 / 0x62ED70 / 0x62EDD0: texture coordinates of corner quad 0..3, given as
    // top-left, top-right, bottom-left, bottom-right.
    void SetCornerTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    // 0x62EEF0 / 0x62EF50 / 0x62EFB0 / 0x62F010: the edge twins, one per edge (the
    // original's all write edge quad 0, as CIFStretchWnd's copy).
    void SetEdgeTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);

    // 0x62F140 / 0x62F160 / 0x62F180 / 0x62F1A0: the size of corner piece 0..3.
    void SetTopLeftCornerSize(const SIZE* pSize);
    void SetTopRightCornerSize(const SIZE* pSize);
    void SetBottomRightCornerSize(const SIZE* pSize);
    void SetBottomLeftCornerSize(const SIZE* pSize);
    // 0x62F280 / 0x62F220 / 0x62F240 / 0x62F260: the size of edge piece 0..3.
    void SetLeftEdgeSize(const SIZE* pSize);
    void SetTopEdgeSize(const SIZE* pSize);
    void SetRightEdgeSize(const SIZE* pSize);
    void SetBottomEdgeSize(const SIZE* pSize);

    // 0x62F720: corner texture coordinates: 0 one piece mirrored into the four corners, 1 one piece
    // rotated into them (the right-side sizes swapped); other modes do nothing. CIFStretchWnd's
    // SetCornerOrientation modes 0 / 1.
    void SetCornerUvMode(int nMode);
    // 0x62F910: edge texture coordinates: 0 the left / top pieces mirrored to the right / bottom,
    // 1 the left piece rotated into all four edges (the top / bottom sizes swapped); other modes do
    // nothing. CIFStretchWnd's SetEdgeOrientation modes 0 / 1.
    void SetEdgeUvMode(int nMode);

    // 0x630700: draw the eight pieces; below full alpha the texture alpha is modulated by byAlpha
    // (texture factor). Unlike CIFStretchWnd::RenderWithOpacity the filtering is left as it is.
    void Draw(BYTE byAlpha);

public:
    DWORD              m_dw000;                 // +0x000 (no access)
    IDirect3DTexture9* m_apCornerTex[4];        // +0x004 corner pieces (texture cache, by name)
    IDirect3DTexture9* m_apEdgeTex[4];          // +0x014 edge pieces
    LString            m_astrCornerName[4];     // +0x024 cache names of the loaded corner pieces
    LString            m_astrEdgeName[4];       // +0x094 cache names of the loaded edge pieces
    SIFVertex          m_aCornerQuad[4][4];     // +0x104 corner quads (TL, TR, BR, BL vertex order)
    SIFVertex          m_aEdgeQuad[4][4];       // +0x284 edge quads
    SIZE               m_aCornerSize[4];        // +0x404 size of each corner piece
    SIZE               m_aEdgeSize[4];          // +0x424 size of each edge piece
    SIZE               m_contentSize;           // +0x444 the content area (0; only the dead
                                                //        SetContentSize writes it)
    DWORD              m_adw44C[3];             // +0x44C (no live access)

private:
    CIFBubbleFrame(const CIFBubbleFrame&);            // not defined
    CIFBubbleFrame& operator=(const CIFBubbleFrame&); // not defined
};

C_ASSERT(sizeof(CIFBubbleFrame) == (sizeof(void*) == 8 ? 1184 : 0x458));
C_ASSERT(offsetof(CIFBubbleFrame, m_apCornerTex) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(CIFBubbleFrame, m_apEdgeTex) == (sizeof(void*) == 8 ? 40 : 0x014));
C_ASSERT(offsetof(CIFBubbleFrame, m_astrCornerName) == (sizeof(void*) == 8 ? 72 : 0x024));
C_ASSERT(offsetof(CIFBubbleFrame, m_astrEdgeName) == (sizeof(void*) == 8 ? 200 : 0x094));
C_ASSERT(offsetof(CIFBubbleFrame, m_aCornerQuad) == (sizeof(void*) == 8 ? 328 : 0x104));
C_ASSERT(offsetof(CIFBubbleFrame, m_aEdgeQuad) == (sizeof(void*) == 8 ? 712 : 0x284));
C_ASSERT(offsetof(CIFBubbleFrame, m_aCornerSize) == (sizeof(void*) == 8 ? 1096 : 0x404));
C_ASSERT(offsetof(CIFBubbleFrame, m_aEdgeSize) == (sizeof(void*) == 8 ? 1128 : 0x424));
C_ASSERT(offsetof(CIFBubbleFrame, m_contentSize) == (sizeof(void*) == 8 ? 1160 : 0x444));
C_ASSERT(offsetof(CIFBubbleFrame, m_adw44C) == (sizeof(void*) == 8 ? 1168 : 0x44C));
