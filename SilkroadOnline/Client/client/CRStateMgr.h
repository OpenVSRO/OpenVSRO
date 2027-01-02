#pragma once

#include "client/renderer/GfxTypes.h"
#include <windows.h>
#include <stddef.h>                     // offsetof
#include <d3d9.h>                       // IDirect3DDevice9, D3DRS_* / D3DTSS_* / D3DSAMP_*, D3DCOLORVALUE
#include "client/renderer/GfxBuffer.h"
#include "client/renderer/GfxTexture.h"
#include "BSLib/PoolStl.h"              // LMap<K,V>::Type
#include "STransformCache.h"
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "client/renderer/GfxShader.h"   // g_gfxStates, GfxVertexDeclaration
#endif

// CRStateMgr (objengine RStateMgr.cpp, "TOOLS & PLUGINS\SimpleViewer\objengine"; no vftable, so no RTTI,
// name after the source file): the render-state cache in front of the D3D9 device. The one instance is
// the static object g_RStateMgr at 0x01112428 (constructed by the static initialiser 0xD79060, destroyed
// at exit by 0xD7E5A0); the device pointer is its first member, so the original reaches the device as
// `*(IDirect3DDevice9**)0x1112428`.
//
// Texture / FVF / texture-stage / sampler / light-enable states are filtered against the cache and set on
// the device at once. Render states are deferred: SetRenderState only records the change in the pending
// map, FlushRenderStates (run by every draw) applies the pending ones and updates the cache. A cache slot
// holds kInvalidState (0xEFFFFFFF) until the first set, so the first set always reaches the device.
//
// The original inlines SetFVF / SetTexture / SetTextureStageState / SetSamplerState and the draw wrappers
// into most draws (the interface quads, the font draws, the object renderer); the port calls these
// members there. The object renderer also inlines a cached LightEnable over m_adwLightEnable.
class CRStateMgr
{
public:
    enum
    {
        kInvalidState     = 0xEFFFFFFF,   // "not set yet" in every cache slot
        kMaxRenderState   = 256,
        kMaxTextureStage  = 8,
        kStageStateStride = 32,           // slots per texture stage (D3DTSS_* 1..32 at type - 1)
        kSamplerStride    = 13,           // slots per sampler (D3DSAMP_* 1..13 at type - 1)
        kMaxLight         = 8,
        // m_adwRenderState[255] (no D3DRS_* has that number) caches the device's software vertex
        // processing switch (CObjRendererVS::SetSoftwareVertexProcessing 0xBEEF60).
        kSoftwareVertexProcessingState = 255
    };

    // Where the states and draws go: the Direct3D 9 device, or the D3D11 state manager.
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    CD3D11StateMgr* Device() const { return &g_gfxStates; }
#else
    GfxDevice* Device() const { return m_pDevice; }
#endif

    // 0xBBEDB0: an empty pending map, the device NULL, texture binding on, every cache slot invalid; the
    // transform block from the pool and zeroed, the draw counters 0. Asserts (RStateMgr.cpp line 25)
    // that it is the only instance.
    CRStateMgr();
    // 0xBBECB0: the transform block back to the pool, the pending map released. The instance count is
    // not decremented (only ever one instance, destroyed at exit).
    ~CRStateMgr();

    // 0xBBEB40: every cache slot invalid (render / FVF / texture-stage / sampler / light-enable states,
    // the eight bound textures -1) and the pending render states dropped (called after a device reset).
    void ResetCachedStates();

    // 0xBBEA10 (inlined accessor): the device every state goes to.
    void SetDevice(GfxDevice* pDevice) { m_pDevice = pDevice; }

    // 0x471360: record the render state for the next FlushRenderStates (a value equal to the cached one
    // cancels a pending change). The device is not called.
    void SetRenderState(D3DRENDERSTATETYPE state, DWORD dwValue);
    // 0x478500: the pending value of state when one is recorded (D3D_OK), else the device's.
    HRESULT GetRenderState(D3DRENDERSTATETYPE state, DWORD* pdwValue);
    // 0x4700A0: set every pending render state on the device (and in the cache), then drop them.
    void FlushRenderStates();

    // 0x470010: SetTextureStageState through the cache (D3D_OK without a device call when cached).
    // The caches are indexed with type - 1 (the original uses type: the last type of a row lands on the
    // next row).
    HRESULT SetTextureStageState(DWORD dwStage, D3DTEXTURESTAGESTATETYPE type, DWORD dwValue)
    {
        DWORD& dwCached = m_adwTextureStageState[kStageStateStride * dwStage + type - 1];
        if ( dwCached == dwValue )
            return D3D_OK;
        dwCached = dwValue;
        return Device()->SetTextureStageState(dwStage, type, dwValue);
    }
    // The cached value of a texture-stage state (kInvalidState while unknown).
    DWORD GetCachedTextureStageState(DWORD dwStage, D3DTEXTURESTAGESTATETYPE type) const
    {
        return m_adwTextureStageState[kStageStateStride * dwStage + type - 1];
    }
    // 0x4784B0: SetSamplerState through the cache (D3D_OK without a device call when cached).
    HRESULT SetSamplerState(DWORD dwSampler, D3DSAMPLERSTATETYPE type, DWORD dwValue)
    {
        DWORD& dwCached = m_adwSamplerState[kSamplerStride * dwSampler + type - 1];
        if ( dwCached == dwValue )
            return D3D_OK;
        dwCached = dwValue;
        return Device()->SetSamplerState(dwSampler, type, dwValue);
    }
    // 0x4702D0: SetTexture through the cache; nothing at all while texture binding is off.
    HRESULT SetTexture(DWORD dwStage, GfxBaseTexture* pTexture)
    {
        if ( m_apTexture[dwStage] == pTexture || !m_bTextureEnabled )
            return D3D_OK;
        m_apTexture[dwStage] = pTexture;
        return Device()->SetTexture(dwStage, pTexture);
    }
    // (Inlined by CObjRendererVS's light slots): LightEnable through m_adwLightEnable.
    HRESULT LightEnable(DWORD dwIndex, BOOL bEnable)
    {
        DWORD& dwCached = m_adwLightEnable[dwIndex];
        if ( dwCached == (DWORD)bEnable )
            return D3D_OK;
        dwCached = bEnable;
        return Device()->LightEnable(dwIndex, bEnable);
    }
    // 0x470310: SetFVF through the cache; while a vertex shader is bound only the cache is updated.
    HRESULT SetFVF(DWORD dwFVF)
    {
        if ( m_dwFVF == dwFVF )
            return D3D_OK;
        m_dwFVF = dwFVF;
        if ( m_pVertexShader )
            return D3D_OK;
        return Device()->SetFVF(dwFVF);
    }
    // 0xBEE910: SetVertexShader through the cache (a NULL shader is always set). Unbinding the shader
    // re-applies the cached FVF.
    HRESULT SetVertexShader(GfxVertexShader* pShader)
    {
        if ( pShader && m_pVertexShader == pShader )
            return D3D_OK;
        m_pVertexShader = pShader;
        HRESULT hr = Device()->SetVertexShader(pShader);
        if ( !pShader && m_dwFVF != kInvalidState )
            Device()->SetFVF(m_dwFVF);
        return hr;
    }

    // What the game did on the device itself, uncached: transforms, lights, material, viewport, frame.
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pMatrix)
    {
        return Device()->SetTransform(state, pMatrix);
    }
    HRESULT SetLight(DWORD dwIndex, const D3DLIGHT9* pLight) { return Device()->SetLight(dwIndex, pLight); }
    HRESULT SetMaterial(const D3DMATERIAL9* pMaterial) { return Device()->SetMaterial(pMaterial); }
    HRESULT SetViewport(const D3DVIEWPORT9* pViewport) { return Device()->SetViewport(pViewport); }
    HRESULT GetViewport(D3DVIEWPORT9* pViewport) { return Device()->GetViewport(pViewport); }
    HRESULT Clear(DWORD dwCount, const D3DRECT* pRects, DWORD dwFlags, D3DCOLOR color, float fZ, DWORD dwStencil)
    {
        return Device()->Clear(dwCount, pRects, dwFlags, color, fZ, dwStencil);
    }
    HRESULT BeginScene() { return Device()->BeginScene(); }
    HRESULT EndScene() { return Device()->EndScene(); }
    HRESULT GetTextureStageState(DWORD dwStage, D3DTEXTURESTAGESTATETYPE type, DWORD* pdwValue)
    {
        return Device()->GetTextureStageState(dwStage, type, pdwValue);
    }
    // Past the cache (the original calls the device): the light switch and a render state at once.
    HRESULT SetDeviceLightEnable(DWORD dwIndex, BOOL bEnable) { return Device()->LightEnable(dwIndex, bEnable); }
    HRESULT SetDeviceRenderState(D3DRENDERSTATETYPE state, DWORD dwValue)
    {
        return Device()->SetRenderState(state, dwValue);
    }
    HRESULT SetSoftwareVertexProcessing(BOOL bSoftware)
    {
        return Device()->SetSoftwareVertexProcessing(bSoftware);
    }

    // Also not cached, for the same reason.
    HRESULT SetClipPlane(DWORD nIndex, const float* pfPlane)
    {
        return Device()->SetClipPlane(nIndex, pfPlane);
    }
    HRESULT SetVertexDeclaration(GfxVertexDeclaration* pDeclaration)
    {
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
        return Device()->SetVertexDeclaration(pDeclaration ? pDeclaration->elements : NULL);
#else
        return Device()->SetVertexDeclaration(pDeclaration);
#endif
    }
    HRESULT SetVertexShaderConstantF(UINT nRegister, const float* pfData, UINT nCount)
    {
        return Device()->SetVertexShaderConstantF(nRegister, pfData, nCount);
    }

    // The streams and the index buffer, not cached (the original calls the device directly; here so
    // that the D3D11 manager can take the same calls).
    HRESULT SetStreamSource(UINT nStream, GfxVertexBuffer* pBuffer, UINT nOffset, UINT nStride)
    {
        return Device()->SetStreamSource(nStream, pBuffer, nOffset, nStride);
    }
    HRESULT SetIndices(GfxIndexBuffer* pBuffer)
    {
        return Device()->SetIndices(pBuffer);
    }

    // Render target and depth buffer, not cached; the Get* results are to be released.
    HRESULT SetRenderTarget(DWORD nIndex, GfxSurface* pSurface)
    {
        return Device()->SetRenderTarget(nIndex, pSurface);
    }
    HRESULT GetRenderTarget(DWORD nIndex, GfxSurface** ppSurface)
    {
        return Device()->GetRenderTarget(nIndex, ppSurface);
    }
    HRESULT SetDepthStencilSurface(GfxSurface* pSurface)
    {
        return Device()->SetDepthStencilSurface(pSurface);
    }
    HRESULT GetDepthStencilSurface(GfxSurface** ppSurface)
    {
        return Device()->GetDepthStencilSurface(ppSurface);
    }

    // 0x470060: FlushRenderStates, the counters, then DrawPrimitive.
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE type, UINT nStartVertex, UINT nPrimitiveCount)
    {
        FlushRenderStates();
        m_nPrimitiveCount += nPrimitiveCount;
        ++m_nDrawCallCount;
        return Device()->DrawPrimitive(type, nStartVertex, nPrimitiveCount);
    }
    // 0x4E6370: FlushRenderStates, the counters, then DrawIndexedPrimitive.
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT nBaseVertex, UINT nMinIndex, UINT nNumVertices,
                                 UINT nStartIndex, UINT nPrimitiveCount)
    {
        FlushRenderStates();
        m_nPrimitiveCount += nPrimitiveCount;
        ++m_nDrawCallCount;
        return Device()->DrawIndexedPrimitive(type, nBaseVertex, nMinIndex, nNumVertices, nStartIndex,
                                               nPrimitiveCount);
    }
    // 0x478620: FlushRenderStates, the counters, then DrawPrimitiveUP.
    HRESULT DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT nPrimitiveCount, const void* pVertices, UINT nStride)
    {
        FlushRenderStates();
        m_nPrimitiveCount += nPrimitiveCount;
        ++m_nDrawCallCount;
        return Device()->DrawPrimitiveUP(type, nPrimitiveCount, pVertices, nStride);
    }
    // (Inlined only; SWorld::RenderTerrainPasses' decals): FlushRenderStates, the counters, then
    // DrawIndexedPrimitiveUP.
    HRESULT DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type, UINT nMinIndex, UINT nNumVertices, UINT nPrimitiveCount,
                                   const void* pIndices, D3DFORMAT indexFormat, const void* pVertices,
                                   UINT nStride)
    {
        FlushRenderStates();
        m_nPrimitiveCount += nPrimitiveCount;
        ++m_nDrawCallCount;
        return Device()->DrawIndexedPrimitiveUP(type, nMinIndex, nNumVertices, nPrimitiveCount, pIndices,
                                                 indexFormat, pVertices, nStride);
    }

public:
    GfxDevice*       m_pDevice;                                            // +0x000
    DWORD                   m_adwRenderState[kMaxRenderState];                    // +0x004 by D3DRS_*
    DWORD                   m_dwFVF;                                              // +0x404
    GfxBaseTexture*  m_apTexture[kMaxTextureStage];                        // +0x408 (-1 = unknown)
    DWORD                   m_adwTextureStageState[kMaxTextureStage * kStageStateStride]; // +0x428 [32*stage+type]
    DWORD                   m_adwSamplerState[kMaxTextureStage * kSamplerStride]; // +0x828 [13*sampler+type]
    DWORD                   m_adwLightEnable[kMaxLight];                          // +0x9C8
    BYTE                    m_ab9E8[8];                                           // +0x9E8 not used
    D3DCOLORVALUE           m_light0Diffuse;   // +0x9F0 light 0 colours (CObjRendererVS::SetDirectionalLight)
    D3DCOLORVALUE           m_light0Ambient;   // +0xA00
    D3DCOLORVALUE           m_light1Diffuse;   // +0xA10 light 1 diffuse (CObjRendererVS::SetPointLight)
    BOOL                    m_bTextureEnabled;                                    // +0xA20 SetTexture works (1)
    STransformCache*        m_pTransformCache;                                    // +0xA24 g_transformPool192 block
    int                     m_nPrimitiveCount;                                    // +0xA28 frame statistics
    int                     m_nDrawCallCount;                                     // +0xA2C
    GfxVertexShader* m_pVertexShader;                                      // +0xA30 bound shader (SetFVF only caches)
    LMap<DWORD, DWORD>::Type m_mapPendingRenderState;                             // +0xA34 state -> value

    static int s_nRef;                                                            // 0x011123D0 instances

private:
    CRStateMgr(const CRStateMgr&);              // not defined
    CRStateMgr& operator=(const CRStateMgr&);   // not defined
};

// 0x01112428: the render-state cache (and through its m_pDevice, the D3D9 device of every draw).
extern CRStateMgr g_RStateMgr;
