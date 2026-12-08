#include "SGFontChar.h"
#include "CGFontCharManager.h"   // g_aGFontQuad_EEDDA8 (the shared screen quad of the older font draws)
#include "Client/Graphics/Shader/CRStateMgr.h"          // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "Client/Graphics/Buffer/ISNGDynVB.h"           // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include "Client/Graphics/Device/CD3DApplication.h"     // g_fBackBufferWidth / g_fBackBufferHeight (the screen clip)
#include <d3d9.h>
#include <math.h>                // fabs

namespace
{
    const DWORD kFontFVF = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104

    // The texture coordinates of the glyph into the shared quad (TL, TR, BR, BL).
    void SetQuadUV(const SGFontChar* pGlyph)
    {
        g_aGFontQuad_EEDDA8[0].u = pGlyph->uMin; g_aGFontQuad_EEDDA8[0].v = pGlyph->vMin;
        g_aGFontQuad_EEDDA8[1].u = pGlyph->uMax; g_aGFontQuad_EEDDA8[1].v = pGlyph->vMin;
        g_aGFontQuad_EEDDA8[2].u = pGlyph->uMax; g_aGFontQuad_EEDDA8[2].v = pGlyph->vMax;
        g_aGFontQuad_EEDDA8[3].u = pGlyph->uMin; g_aGFontQuad_EEDDA8[3].v = pGlyph->vMax;
    }

    // The positions of the shared quad, then the quad through the font vertex ring as a triangle fan.
    void DrawQuad(float fLeft, float fTop, float fRight, float fBottom)
    {
        g_aGFontQuad_EEDDA8[0].x = fLeft;  g_aGFontQuad_EEDDA8[0].y = fTop;
        g_aGFontQuad_EEDDA8[1].x = fRight; g_aGFontQuad_EEDDA8[1].y = fTop;
        g_aGFontQuad_EEDDA8[2].x = fRight; g_aGFontQuad_EEDDA8[2].y = fBottom;
        g_aGFontQuad_EEDDA8[3].x = fLeft;  g_aGFontQuad_EEDDA8[3].y = fBottom;
        int nBaseVertex;
        if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, g_aGFontQuad_EEDDA8,
                                                       sizeof(SNGFontVertex) * 4, &nBaseVertex) )
        {
            IDirect3DVertexBuffer9* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            g_RStateMgr.m_pDevice->SetStreamSource(0, pBuffer, 0, sizeof(SNGFontVertex));
            g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
        }
    }
}

// 0x8B0720 (the pool's New: Alloc, then this): the STexDescEG constructor (0xBBDC20) by the member.
SGFontChar::SGFontChar()
{
}

// 0x8B0890 (the pool's Delete: CheckFree, this, then the free list): the STexDescEG destructor
// (0xBBDC30) by the member.
SGFontChar::~SGFontChar()
{
}

// 0x8B2290
void SGFontChar::Draw(float x, float y, DWORD dwColor, int bShadow, float fScale)
{
    const float fRight = (float)tex.GetSlotWidth() * fScale + x;
    const float fBottom = (float)tex.GetSlotHeight() * fScale + y;
    if ( !(fRight >= 0.0f && g_fBackBufferWidth >= x && fBottom >= 0.0f && g_fBackBufferHeight >= y) )
        return;

    SetQuadUV(this);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(tex.GetTexture()));
    g_RStateMgr.SetFVF(kFontFVF);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    // Point sampling near the unit scale, linear otherwise.
    if ( fabs(fScale - 1.0f) <= 0.1000000014901161 )
    {
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    }
    else
    {
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    }

    if ( bShadow )
    {
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor & 0xFF000000);
        DrawQuad(x + 1.0f, y + 1.0f, fRight + 1.0f, fBottom + 1.0f);
    }
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    DrawQuad(x, y, fRight, fBottom);
}

// 0x8B1F80
void SGFontChar::DrawHighlighted(float x, float y, int nWidth)
{
    const float fRight = (float)nWidth + x;
    const float fBottom = (float)tex.GetSlotHeight() + y;

    SetQuadUV(this);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetFVF(kFontFVF);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    // Inverted colour: the white factor times (1 - destination), nothing of the destination kept.
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVDESTCOLOR);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);

    DrawQuad(x, y, fRight, fBottom);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}
