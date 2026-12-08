#include "CIFBubbleFrame.h"
#include "Client/Graphics/Texture/CTextureCache.h"                      // ReleaseCachedTextureByName
#include "Client/Interface/IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "Client/Graphics/Shader/CRStateMgr.h"                         // g_RStateMgr (0x01112428)

namespace
{
    // One texture coordinate pair per quad vertex (TL, TR, BR, BL).
    struct SQuadUV
    {
        float u, v;
    };

    // SetCornerUvMode (0x62F720): the texture coordinates of the four corner quads per mode.
    const SQuadUV s_aCornerUV[2][4][4] =
    {
        {   // 0: one piece mirrored into the corners
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {1,0}, {0,0}, {0,1}, {1,1} },
            { {1,1}, {0,1}, {0,0}, {1,0} }, { {0,1}, {1,1}, {1,0}, {0,0} },
        },
        {   // 1: one piece rotated into the corners
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
            { {1,1}, {0,1}, {0,0}, {1,0} }, { {1,0}, {1,1}, {0,1}, {0,0} },
        },
    };

    // SetEdgeUvMode (0x62F910): the texture coordinates of the four edge quads per mode.
    const SQuadUV s_aEdgeUV[2][4][4] =
    {
        {   // 0: the left / top pieces mirrored to the right / bottom
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,0}, {1,0}, {1,1}, {0,1} },
            { {1,0}, {0,0}, {0,1}, {1,1} }, { {0,1}, {1,1}, {1,0}, {0,0} },
        },
        {   // 1: the left piece rotated into the four edges
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
            { {1,1}, {0,1}, {0,0}, {1,0} }, { {1,0}, {1,1}, {0,1}, {0,0} },
        },
    };

    void ApplyQuadUVs(SIFVertex (*aQuad)[4], const SQuadUV (*aUV)[4])
    {
        for ( int nQuad = 0; nQuad < CIFBubbleFrame::PIECE_COUNT; ++nQuad )
        {
            for ( int nVertex = 0; nVertex < 4; ++nVertex )
            {
                aQuad[nQuad][nVertex].u = aUV[nQuad][nVertex].u;
                aQuad[nQuad][nVertex].v = aUV[nQuad][nVertex].v;
            }
        }
    }

    // The texture-coordinate setters take the quad's corners as TL, TR, BL, BR.
    void SetQuadTexCoords(SIFVertex* q, float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                          float uBR, float vBR)
    {
        q[0].u = uTL; q[0].v = vTL;
        q[1].u = uTR; q[1].v = vTR;
        q[2].u = uBR; q[2].v = vBR;
        q[3].u = uBL; q[3].v = vBL;
    }
}

// 0x62FBC0
CIFBubbleFrame::CIFBubbleFrame()
{
    m_contentSize.cx = 0;
    m_contentSize.cy = 0;
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        m_apEdgeTex[i] = NULL;
        m_aCornerSize[i].cx = 0;
        m_aCornerSize[i].cy = 0;
        m_aEdgeSize[i].cx = 0;
        m_aEdgeSize[i].cy = 0;
        for ( int nVertex = 0; nVertex < 4; ++nVertex )
        {
            m_aCornerQuad[i][nVertex].z = 1.0f;
            m_aCornerQuad[i][nVertex].rhw = 0.1f;
            m_aEdgeQuad[i][nVertex].z = 1.0f;
            m_aEdgeQuad[i][nVertex].rhw = 0.1f;
        }
    }
    SetCornerUvMode(0);
    SetEdgeUvMode(1);
}

// 0x62FD20
CIFBubbleFrame::~CIFBubbleFrame()
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        m_apEdgeTex[i] = NULL;
        if ( m_astrCornerName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrCornerName[i]);
            m_astrCornerName[i].assign("", (size_t)0);
        }
        if ( m_astrEdgeName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrEdgeName[i]);
            m_astrEdgeName[i].assign("", (size_t)0);
        }
    }
    // The name strings - implicit.
}

// 0x62ECB0
void CIFBubbleFrame::SetCornerTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                         float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_TOP_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62ED10
void CIFBubbleFrame::SetCornerTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                         float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_TOP_RIGHT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62ED70
void CIFBubbleFrame::SetCornerTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                         float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_BOTTOM_RIGHT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62EDD0
void CIFBubbleFrame::SetCornerTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                         float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_BOTTOM_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62EEF0
void CIFBubbleFrame::SetEdgeTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                       float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62EF50. BUG(CL-2108): writes edge quad 0, not the top edge.
void CIFBubbleFrame::SetEdgeTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                       float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62EFB0. BUG(CL-2108): writes edge quad 0, not the right edge.
void CIFBubbleFrame::SetEdgeTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                       float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62F010. BUG(CL-2108): writes edge quad 0, not the bottom edge.
void CIFBubbleFrame::SetEdgeTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                       float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x62F140
void CIFBubbleFrame::SetTopLeftCornerSize(const SIZE* pSize)
{
    m_aCornerSize[CORNER_TOP_LEFT] = *pSize;
}

// 0x62F160
void CIFBubbleFrame::SetTopRightCornerSize(const SIZE* pSize)
{
    m_aCornerSize[CORNER_TOP_RIGHT] = *pSize;
}

// 0x62F180
void CIFBubbleFrame::SetBottomRightCornerSize(const SIZE* pSize)
{
    m_aCornerSize[CORNER_BOTTOM_RIGHT] = *pSize;
}

// 0x62F1A0
void CIFBubbleFrame::SetBottomLeftCornerSize(const SIZE* pSize)
{
    m_aCornerSize[CORNER_BOTTOM_LEFT] = *pSize;
}

// 0x62F280
void CIFBubbleFrame::SetLeftEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_LEFT] = *pSize;
}

// 0x62F220
void CIFBubbleFrame::SetTopEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_TOP] = *pSize;
}

// 0x62F240
void CIFBubbleFrame::SetRightEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_RIGHT] = *pSize;
}

// 0x62F260
void CIFBubbleFrame::SetBottomEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_BOTTOM] = *pSize;
}

// 0x62F720
void CIFBubbleFrame::SetCornerUvMode(int nMode)
{
    if ( nMode != 0 && nMode != 1 )
        return;
    ApplyQuadUVs(m_aCornerQuad, s_aCornerUV[nMode]);
    if ( nMode == 1 )
    {
        // The rotated top-right / bottom-left pieces are the top-left piece turned on its side.
        m_aCornerSize[CORNER_TOP_RIGHT].cx   = m_aCornerSize[CORNER_TOP_LEFT].cy;
        m_aCornerSize[CORNER_TOP_RIGHT].cy   = m_aCornerSize[CORNER_TOP_LEFT].cx;
        m_aCornerSize[CORNER_BOTTOM_LEFT].cx = m_aCornerSize[CORNER_TOP_LEFT].cy;
        m_aCornerSize[CORNER_BOTTOM_LEFT].cy = m_aCornerSize[CORNER_TOP_LEFT].cx;
    }
}

// 0x62F910
void CIFBubbleFrame::SetEdgeUvMode(int nMode)
{
    if ( nMode != 0 && nMode != 1 )
        return;
    ApplyQuadUVs(m_aEdgeQuad, s_aEdgeUV[nMode]);
    if ( nMode == 1 )
    {
        // The top and bottom edges are the left piece turned on its side.
        m_aEdgeSize[EDGE_TOP].cx    = m_aEdgeSize[EDGE_LEFT].cy;
        m_aEdgeSize[EDGE_TOP].cy    = m_aEdgeSize[EDGE_LEFT].cx;
        m_aEdgeSize[EDGE_BOTTOM].cx = m_aEdgeSize[EDGE_LEFT].cy;
        m_aEdgeSize[EDGE_BOTTOM].cy = m_aEdgeSize[EDGE_LEFT].cx;
    }
}

// 0x630700
void CIFBubbleFrame::Draw(BYTE byAlpha)
{
    if ( byAlpha != 255 )
    {
        // Texture alpha times the texture-factor alpha.
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)byAlpha << 24);
    }
    // The fog state is read (and not used afterwards) and fog switched off.
    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        g_RStateMgr.SetTexture(0, m_apCornerTex[i]);
        IFDraw::DrawQuadFan(m_aCornerQuad[i]);
    }
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        g_RStateMgr.SetTexture(0, m_apEdgeTex[i]);
        IFDraw::DrawQuadFan(m_aEdgeQuad[i]);
    }

    if ( byAlpha != 255 )
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
}
