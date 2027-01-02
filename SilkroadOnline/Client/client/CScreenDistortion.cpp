#include "client/renderer/GfxTypes.h"
#include "CScreenDistortion.h"
#include <stdlib.h>              // free (operator new maps to malloc in this CRT)
#include <math.h>               // sqrtf
#include "BSLib/BSDebug.h"      // BSAssertDialog
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the view-projection matrix of this frame
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "EngineCommon/EngineMath.h"   // Vector3::TransformCoord (0x410C30)

static const char* const s_szFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ScreenDistortion.cpp";

// Texture-bind cache (shared with the other render paths).
// Stage-0 colour-op / colour-arg caches (shared with CTextBoard).
// Frame draw statistics.

namespace {
    const DWORD DISTORTION_FVF = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CScreenDistortion::CScreenDistortion()
{
    m_pVs = 0;
    m_pIndices = 0;
    m_nVCountLine = 0;
    m_nFaceCount = 0;
    m_nScreenW = 0;
    m_nScreenH = 0;
    // m_listEffects default-constructs empty.
}

CScreenDistortion::~CScreenDistortion()
{
    ReleaseBuffers();
    m_listEffects.clear();
}

// ---- buffer management ---------------------------------------------------------------------------
void CScreenDistortion::ReleaseBuffers()
{
    // operator new/free pairing (operator new maps to malloc in this CRT).
    // The pointers are nulled afterwards (the original leaves them, a second release frees them
    // again).
    if (m_pVs)
        free(m_pVs);
    m_pVs = NULL;
    if (m_pIndices)
        free(m_pIndices);
    m_pIndices = NULL;
}

WORD* CScreenDistortion::GetIndices() const
{
    return m_pIndices;
}

// ---- CreateGrid (slot 0) -------------------------------------------------------------------------
void CScreenDistortion::CreateGrid(int nVCountLine)
{
    if (nVCountLine <= 1)
        BSAssertDialog(44, s_szFile, "nVCountLine > 1");   // quirk 4: execution continues anyway

    if (nVCountLine == m_nVCountLine)
        return;

    ReleaseBuffers();
    m_nVCountLine = nVCountLine;
    const int n = nVCountLine;

    m_pVs = static_cast<SDistortionVertex*>(::operator new(sizeof(SDistortionVertex) * n * n));
    m_nFaceCount = (n - 1) * (2 * n - 2);   // 2*(n-1)^2 triangles

    for (int i = 0; i < n * n; ++i)
    {
        m_pVs[i].z = 1.0f;     // x/y/u/v are filled per render
        m_pVs[i].rhw = 1.0f;
    }

    m_pIndices = static_cast<WORD*>(::operator new(sizeof(WORD) * 3 * m_nFaceCount));
    int nWritten = 0;
    for (int row = 0; row < n - 1; ++row)
    {
        for (int col = 0; col < n - 1; ++col)
        {
            const WORD a = (WORD)(row * n + col);
            const WORD b = (WORD)((row + 1) * n + col);   // quirk 9: 16-bit, overflows above 256x256
            m_pIndices[nWritten++] = a;
            m_pIndices[nWritten++] = (WORD)(a + 1);
            m_pIndices[nWritten++] = (WORD)(b + 1);
            m_pIndices[nWritten++] = a;
            m_pIndices[nWritten++] = (WORD)(b + 1);
            m_pIndices[nWritten++] = b;
        }
    }
    if (m_nFaceCount * 3 != nWritten)
        BSAssertDialog(84, s_szFile, "nFaceCount * 3 == written");
}

// ---- RenderEffect --------------------------------------------------------------------------------
bool CScreenDistortion::RenderEffect(int dt, SDistortionEffect* pFx, const float* pViewProj)
{
    pFx->dwElapsed += (DWORD)dt;
    const unsigned e = pFx->dwElapsed;
    const unsigned D = pFx->dwDuration;
    const float s = pFx->fStrength;
    const float s2 = s * 1.2f;

    float amp;
    bool bExpired = false;
    if (e < D)
        amp = (float)e / (float)D * s;
    else if (e < D + 60)
        amp = (float)(e - D) / 60.0f * (s2 - s) + s;
    else if (e < D + 70)
        amp = s2 - (float)(e - D - 60) / 10.0f * s2;
    else
    {
        amp = 0.0f;           // quirk 7: still draws one identity frame before the caller erases it
        bExpired = true;
    }

    const float W = (float)m_nScreenW;
    const float H = (float)m_nScreenH;
    float cx, cy, radius;

    if ((pFx->dwType & 2) == 0)
    {
        // type 1: screen-space.
        cx = (float)pFx->nScreenX;
        cy = (float)pFx->nScreenY;
        radius = pFx->fRadius;
    }
    else
    {
        // type 2: world-space. quirk 5: no behind-camera (w<=0) guard.
        // 0x410C30: out = in * matrix (no perspective divide; divided by out[2] here).
        const Matrix44* pMatrix = reinterpret_cast<const Matrix44*>(pViewProj);
        Vector3 in0 = { pFx->vWorldPos.x, pFx->vWorldPos.y, pFx->vWorldPos.z };
        Vector3 p0;
        Vector3::TransformCoord(&p0, &in0, pMatrix);
        const float ndc0x = p0[0] / p0[2];
        const float ndc0y = p0[1] / p0[2];
        const float sx = ndc0x * 0.5f + 0.5f;
        const float sy = 1.0f - (ndc0y * 0.5f + 0.5f);
        if (sx < 0.0f || sx > 1.0f || sy < 0.0f || sy > 1.0f)
            return bExpired;   // off-screen: skipped, but dwElapsed already advanced (quirk 7)

        Vector3 in1 = { pFx->vWorldPos.x, pFx->vWorldPos.y + pFx->fRadius, pFx->vWorldPos.z };
        Vector3 p1;
        Vector3::TransformCoord(&p1, &in1, pMatrix);
        const float ndc1x = p1[0] / p1[2];
        const float ndc1y = p1[1] / p1[2];
        const float dx = (ndc0x - ndc1x) * W;   // quirk 5: missing 0.5 NDC->pixel factor (radius doubled)
        const float dy = (ndc0y - ndc1y) * H;
        radius = sqrtf(dx * dx + dy * dy);
        if (radius < 20.0f)
            return bExpired;
        if (radius > 200.0f)
            radius = 200.0f;
        cx = W * sx;
        cy = H * sy;
    }

    // Warp the grid: pixels inside the circle are pinched toward the centre by amp.
    const int n = m_nVCountLine;
    const float step = 2.0f * radius / (float)(n - 1);
    const float r2 = radius * radius;
    for (int row = 0; row < n; ++row)
    {
        for (int col = 0; col < n; ++col)
        {
            const float offY = row * step - radius;
            const float offX = col * step - radius;
            SDistortionVertex* v = &m_pVs[row * n + col];
            v->x = cx + offX;
            v->y = cy + offY;
            const float d2 = offX * offX + offY * offY;
            if (d2 >= r2)
            {
                v->u = v->x / W;
                v->v = v->y / H;
            }
            else
            {
                const float k = 1.0f - (1.0f - d2 / r2) * amp;
                v->u = (offX * k + cx) / W;
                v->v = (offY * k + cy) / H;
            }
        }
    }

    g_RStateMgr.FlushRenderStates();
    g_RStateMgr.m_nPrimitiveCount += m_nFaceCount;
    ++g_RStateMgr.m_nDrawCallCount;
    g_RStateMgr.DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, n * n, m_nFaceCount,
                                     m_pIndices, D3DFMT_INDEX16, m_pVs, sizeof(SDistortionVertex));
    return bExpired;
}

// ---- RenderDistortions (slot 1) ------------------------------------------------------------------
void CScreenDistortion::RenderDistortions(int dt, GfxTexture* pSceneTex)
{
    if (m_listEffects.empty())
        return;

    // Bind the scene texture (cached).
    g_RStateMgr.SetTexture(0, pSceneTex);

    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 0);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);

    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 0);

    g_RStateMgr.SetFVF(DISTORTION_FVF);

    const float* pViewProj = *g_GlobalObj.GetViewProjection();   // 0xBBDF70
    if (!m_pVs)
        BSAssertDialog(248, s_szFile, "m_pVs");

    for (LList<SDistortionEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); )
    {
        if (RenderEffect(dt, &*it, pViewProj))
            it = m_listEffects.erase(it);
        else
            ++it;
    }

    // quirk 6: only COLOROP and ZENABLE are restored; blend/fog/lighting/FVF/texture stay as set.
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
}

// ---- trivial slots -------------------------------------------------------------------------------
bool CScreenDistortion::IsActive()
{
    return !m_listEffects.empty();
}

void CScreenDistortion::SetScreenSize(int cx, int cy)
{
    m_nScreenW = cx;   // quirk: no vertex rebuild; UVs are recomputed each render
    m_nScreenH = cy;
}

void CScreenDistortion::AddWorldDistortion(DWORD dwDuration, const D3DXVECTOR3* pPos,
                                           float fRadius, float fStrength)
{
    SDistortionEffect fx;   // default ctor: type 2, elapsed 0
    fx.dwType = 2;
    fx.vWorldPos = *pPos;
    fx.fRadius = fRadius;
    fx.dwDuration = dwDuration;
    fx.fStrength = fStrength - 1.0f;   // quirk 10: stored as scale-1 (strength 1.0 => no effect)
    fx.dwElapsed = 0;
    m_listEffects.push_back(fx);
}

void CScreenDistortion::AddScreenDistortion(DWORD dwDuration, int nX, int nY,
                                            float fRadius, float fStrength)
{
    SDistortionEffect fx;
    fx.dwType = 1;
    fx.nScreenX = nX;
    fx.nScreenY = nY;
    fx.fRadius = fRadius;
    fx.dwDuration = dwDuration;
    fx.fStrength = fStrength - 1.0f;
    fx.dwElapsed = 0;
    m_listEffects.push_back(fx);
}

// ---- factory (0xBBDDD0) --------------------------------------------------------------------------
IScreenDistortion* CreateScreenDistortion(int nVCountLine)
{
    CScreenDistortion* pObj = new CScreenDistortion();   // operator new(0x28) + ctor
    pObj->CreateGrid(nVCountLine);
    return pObj;
}
