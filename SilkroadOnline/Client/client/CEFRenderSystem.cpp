#include "CEFRenderSystem.h"

#include <string.h>              // memcpy
#include "BSLib/PoolStl.h"       // LVector<T>::Type (the CPU staging buffers)
#include "CEFEffect.h"      // g_bEFBatchRender (0xEDBD44): apply the batch states before each draw
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "BSLib/BSDebug.h"

// The one process-wide instance (0x1119EB4).
CEFRenderSystem g_EFRenderSystem;

// The geometry buffers (EFGlobal.h): the CPU staging copies (filled by AppendGeometry, drained by Flush,
// sized to the per-batch cap by AllocateEFStagingBuffers; CEFRenderSystem tracks the live counts in
// m_nQueuedVertices / m_nQueuedIndices), the effect index buffer and the client's dynamic vertex buffer.
#include "CVBDynamic.h"              // g_DynamicVB (0x1119F58)
#include "EFGlobal.h"                // g_EFStagingVertices / g_EFStagingIndices / g_EFDynamicIB
#include "SEFControllerRegistry.h"   // g_bEFControllerMode (0x1119EAC): per-batch cap selector (25000 vs 2500)

namespace {
    const DWORD EF_FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;   // 0x142
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CEFRenderSystem::CEFRenderSystem()
{
    m_ePrimitiveType  = (D3DPRIMITIVETYPE)0;
    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;
    m_dwRenderMode    = 0;
    m_pTexture        = NULL;
    m_pRenderStates   = NULL;
}

CEFRenderSystem::~CEFRenderSystem()
{
}

// ---- trivial setters -----------------------------------------------------------------------------
void CEFRenderSystem::SetTexture(IDirect3DBaseTexture9* pTexture)
{
    m_pTexture = pTexture;
}

void CEFRenderSystem::SetRenderStates(const SEFRenderStates* pStates)
{
    m_pRenderStates = pStates;
}

void CEFRenderSystem::SetRenderMode(DWORD dwMode)
{
    m_dwRenderMode = dwMode;   // quirk: stored, never read by this class
}

// ---- BeginRender (0xCAF880) ----------------------------------------------------------------------
void CEFRenderSystem::BeginRender()
{
    m_ePrimitiveType  = (D3DPRIMITIVETYPE)0;
    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;

    g_RStateMgr.SetVertexShader(NULL);
    g_RStateMgr.SetFVF(EF_FVF);
    // Terrain and water use projected, multiple-stage texture coordinates.
    // Particles supply ordinary stage-0 UVs and must not inherit those stages.
    g_RStateMgr.SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    IDirect3DVertexBuffer9* pVB = g_DynamicVB.GetVertexBuffer();
    g_RStateMgr.m_pDevice->SetStreamSource(0, pVB, 0, sizeof(SEFVertex));
    g_RStateMgr.m_pDevice->SetIndices(g_EFDynamicIB.m_pIB);
}

// ---- ApplyRenderStates (0xCAF900) ----------------------------------------------------------------
void CEFRenderSystem::ApplyRenderStates()
{
    g_RStateMgr.SetTexture(0, m_pTexture);

    const SEFRenderStates* rs = m_pRenderStates;
    if (!rs)
        return;

    g_RStateMgr.SetRenderState(D3DRS_CULLMODE,  rs->dwCullMode);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND,  rs->dwSrcBlend);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, rs->dwDestBlend);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, rs->dwColorOp);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, rs->dwColorArg1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, rs->dwColorArg2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, rs->dwAlphaOp);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, rs->dwAlphaArg1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, rs->dwAlphaArg2);

    m_pRenderStates = NULL;
}

// ---- Flush (0xCAFA70) ----------------------------------------------------------------------------
void CEFRenderSystem::Flush()
{
    if (m_nQueuedVertices && m_nQueuedIndices)
    {
        // Upload the staged vertices and indices into the dynamic buffers (the checked-iterator
        // preconditions of the original are the MSVC vector[] debug guards, dropped here). Both calls
        // run before the success check, as in the original.
        int baseVertex = 0;
        DWORD baseIndex = 0;
        int vbOk = g_DynamicVB.UploadVertices(&g_EFStagingVertices[0], sizeof(SEFVertex) * m_nQueuedVertices,
                                              &baseVertex);
        BOOL ibOk = g_EFDynamicIB.SetData(&g_EFStagingIndices[0], 2 * m_nQueuedIndices, &baseIndex);

        if (vbOk && ibOk)
        {
            if (g_bEFBatchRender)
                ApplyRenderStates();

            HRESULT drawResult = D3D_OK;
            switch (m_ePrimitiveType)
            {
                case D3DPT_POINTLIST:     // 1: one primitive per index
                    drawResult = g_RStateMgr.DrawIndexedPrimitive(D3DPT_POINTLIST, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices);
                    break;
                case D3DPT_TRIANGLELIST:  // 4: index count / 3
                    drawResult = g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices / 3);
                    break;
                case D3DPT_TRIANGLESTRIP: // 5: index count - 2
                    drawResult = g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices - 2);
                    break;
                default:
                    break;
            }
            if (FAILED(drawResult))
                BSDebugOutput("Particle draw failed: HRESULT=%08lX vertices=%lu indices=%lu", drawResult, m_nQueuedVertices, m_nQueuedIndices);
        }
    }

    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;
}

// ---- AppendGeometry (0xCAFBC0) -------------------------------------------------------------------
int CEFRenderSystem::AppendGeometry(D3DPRIMITIVETYPE primType, const SEFVertex* pVerts, int nVerts,
                                    const WORD* pIndices, int nIndices)
{
    const int cap = g_bEFControllerMode ? 25000 : 2500;

    if (!pVerts || !pIndices || nVerts <= 0 || nIndices <= 0)
        return 0;

    // Some shipped particle meshes exceed the batching limit. Flushing does not
    // make a single oversized mesh fit into the fixed CPU staging buffers.
    if (nVerts > cap || nIndices > cap)
    {
        Flush();
        if (g_bEFBatchRender)
            ApplyRenderStates();
        UINT primitives = 0;
        if (primType == D3DPT_TRIANGLELIST)
            primitives = nIndices / 3;
        else if (primType == D3DPT_TRIANGLESTRIP && nIndices >= 3)
            primitives = nIndices - 2;
        if (primitives)
        {
            const HRESULT result = g_RStateMgr.DrawIndexedPrimitiveUP(primType, 0, nVerts, primitives,
                pIndices, D3DFMT_INDEX16, pVerts, sizeof(SEFVertex));
            if (FAILED(result))
                BSDebugOutput("Particle draw failed: HRESULT=%08lX vertices=%d indices=%d", result, nVerts, nIndices);
        }
        // DrawIndexedPrimitiveUP clears stream 0 and the index buffer bindings.
        g_RStateMgr.m_pDevice->SetStreamSource(0, g_DynamicVB.GetVertexBuffer(), 0, sizeof(SEFVertex));
        g_RStateMgr.m_pDevice->SetIndices(g_EFDynamicIB.m_pIB);
        return nVerts;
    }

    if (m_ePrimitiveType != primType ||
        (int)(nVerts + m_nQueuedVertices) > cap ||
        (int)(nIndices + m_nQueuedIndices) > cap)
    {
        Flush();
        if (m_ePrimitiveType != primType)
            m_ePrimitiveType = primType;
    }

    // Append the vertices directly into the (pre-sized) staging buffer.
    memcpy(&g_EFStagingVertices[m_nQueuedVertices], pVerts, sizeof(SEFVertex) * nVerts);

    // Append the indices, rebased by the low word of the current queued-vertex count.
    const WORD wBase = (WORD)m_nQueuedVertices;
    for (int i = 0; i < nIndices; ++i)
        g_EFStagingIndices[i + m_nQueuedIndices] = (WORD)(wBase + pIndices[i]);

    m_nQueuedIndices  += nIndices;
    m_nQueuedVertices += nVerts;
    return nVerts;
}

// ---- EndRender (0xCAFCC0) ------------------------------------------------------------------------
void CEFRenderSystem::EndRender()
{
    Flush();
}
