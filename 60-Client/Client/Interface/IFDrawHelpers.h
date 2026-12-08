#pragma once

#include <d3d9.h>          // IDirect3DVertexBuffer9, D3DFVF_*, D3DPT_TRIANGLEFAN
#include "Client/Graphics/Buffer/ISNGDynVB.h"     // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include "Client/Interface/Controls/SIFVertex.h"
#include "Client/Graphics/Shader/CRStateMgr.h"    // g_RStateMgr (0x01112428): the render-state cache and the device

// The interface windows' quad drawing, inlined into every CIF* draw of the original (CIFWnd's
// DrawPrimaryTexture / DrawFlatBuffered, CIFFrame's corner and edge tiles): the cached FVF and stage-0
// texture binds and texture-stage states go through g_RStateMgr; the quad is appended to the ring and
// drawn as a triangle fan of four pre-transformed SIFVertex vertices.

// 0x6554C0 (IFWnd.cpp, CIFWnd.cpp here): stage 0's alpha op and alpha argument 1 back to
// D3DTOP_SELECTARG1 / D3DTA_TEXTURE through the cache.
void RestoreTextureAlphaModes();

// 0x4FA0B0 (index CalculateAtlasCoordinates): the texture coordinates of cell (nColumn, nRow) of an atlas
// fAtlasWidth x fAtlasHeight pixels cut into fCellWidth x fCellHeight cells, written as {u, v} to the four
// corners (top left, top right, bottom right, bottom left).
inline void CalculateAtlasCoordinates(float fAtlasWidth, float fAtlasHeight, float fCellWidth, float fCellHeight,
                                      int nColumn, int nRow, float* pTopLeft, float* pTopRight,
                                      float* pBottomRight, float* pBottomLeft)
{
    const float fLeft   = (float)nColumn * fCellWidth / fAtlasWidth;
    const float fTop    = (float)nRow * fCellHeight / fAtlasHeight;
    const float fRight  = fCellWidth * (float)(nColumn + 1) / fAtlasWidth;
    const float fBottom = fCellHeight * (float)(nRow + 1) / fAtlasHeight;
    pTopLeft[0] = fLeft;      pTopLeft[1] = fTop;
    pTopRight[0] = fRight;    pTopRight[1] = fTop;
    pBottomRight[0] = fRight; pBottomRight[1] = fBottom;
    pBottomLeft[0] = fLeft;   pBottomLeft[1] = fBottom;
}

namespace IFDraw
{
    const DWORD IF_FVF = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104

    // Append four vertices to the dynamic ring and draw them as a triangle fan of two triangles.
    inline void DrawQuadFan(const SIFVertex* pVertices)
    {
        int nBaseVertex;
        if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, pVertices, 4 * sizeof(SIFVertex),
                                                     &nBaseVertex) )
        {
            IDirect3DVertexBuffer9* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            g_RStateMgr.m_pDevice->SetStreamSource(0, pBuffer, 0, sizeof(SIFVertex));
            g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
        }
    }
}
