#include "SScriptLetterbox.h"
#include "Client/Graphics/Device/CD3DApplication.h"   // g_nBackBufferWidth / g_nBackBufferHeight (0x00ED7CB8 / 0x00ED7CBC)
#include "Client/Graphics/Shader/CRStateMgr.h"        // g_RStateMgr (0x01112428)

namespace
{
    const DWORD kBarColor = 0xFF000000;   // opaque black
    const float kBarZ     = 1.0f;
    const float kBarRhw   = 0.1f;
    const DWORD kBarFVF   = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;   // 0x144

    void SetBarVertex(SScriptLetterbox::SVertex& vertex, float x, float y)
    {
        vertex.x = x;
        vertex.y = y;
        vertex.z = kBarZ;
        vertex.rhw = kBarRhw;
        vertex.dwColor = kBarColor;
    }
}

// 0x504550
int SScriptLetterbox::Update(DWORD dwDeltaMs)
{
    if ( byMode == MODE_NONE || byMode == MODE_SHOWN )
        return 0;

    const int nScreenWidth = g_nBackBufferWidth;
    const int nScreenHeight = g_nBackBufferHeight;
    dwElapsedMs += dwDeltaMs;
    if ( byMode == MODE_START )
    {
        if ( dwDurationMs > dwElapsedMs )
        {
            nCurrentHeight = (int)((double)dwElapsedMs / (double)dwDurationMs * (double)nBarHeight);
        }
        else
        {
            dwElapsedMs = dwDurationMs;
            nCurrentHeight = nBarHeight;
            byMode = MODE_SHOWN;
        }
    }
    else if ( byMode == MODE_FINISH )
    {
        if ( dwDurationMs > dwElapsedMs )
            nCurrentHeight = nBarHeight - (int)((double)dwElapsedMs / (double)dwDurationMs * (double)nBarHeight);
        else
            Reset();   // 0x504520; the quads below are still laid out (height 0)
    }

    // The top bar (0, 0) .. (width, height); the bottom bar the same, moved down to the bottom edge.
    const float fWidth = (float)nScreenWidth;
    const float fHeight = (float)nCurrentHeight;
    SetBarVertex(aTop[0], 0.0f, 0.0f);
    SetBarVertex(aTop[1], fWidth, 0.0f);
    SetBarVertex(aTop[2], fWidth, fHeight);
    SetBarVertex(aTop[3], 0.0f, fHeight);
    memcpy(aBottom, aTop, sizeof(aBottom));
    const float fBottom = (float)(nScreenHeight - nCurrentHeight);
    for ( int i = 0; i < 4; ++i )
        aBottom[i].y += fBottom;
    return 1;
}

// 0x51F320
void SScriptLetterbox::Draw()
{
    if ( byMode == MODE_NONE )
        return;
    g_RStateMgr.SetFVF(kBarFVF);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aTop, sizeof(SVertex));
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aBottom, sizeof(SVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}
