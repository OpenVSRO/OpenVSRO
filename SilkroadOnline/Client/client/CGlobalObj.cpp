#include "client/renderer/GfxTypes.h"
#include "CGlobalObj.h"
#include "CRStateMgr.h"                         // g_RStateMgr: the device and the transform block
#include "CPrimTexture.h"                       // the cached textures (SetTextureLOD)
#include "DDJTexture.h"                         // SetScratchBuffer
#include "EngineCommon/AllocPoolAlign16.h"      // CAllocPoolAlign16
#include "CFrustum.h"                          // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "CObjRendererVS.h"                   // the object renderer CreateObjectRenderer makes
#include "CTextureMgr.h"                       // g_TextureMgr (the texture page manager)
#include "CDxSound.h"                          // the audio device (AdvanceFrameClock)
#include <new>                                  // operator new
#include <stdlib.h>                             // free
#include <string.h>                             // memset

// 0x01112F60 ("S00079", built by the static initializer 0xD790C0 before g_GlobalObj): the pool of the
// 192-byte block of CGlobalObj.
CAllocPoolAlign16<0x5330303037390000ULL, 192, 1000, 1> g_globalObjPool192;

// 0x01112FB0 (static initializer 0xD79100, destroyed at exit by 0xD7E5F0).
CGlobalObj g_GlobalObj;

namespace
{
    // The vertex shader 1.1 and the constants the skinning shader keeps for itself (InitDeviceCaps).
    const DWORD kVertexShader11 = D3DVS_VERSION(1, 1);
    const DWORD kReservedShaderConstants = 26;
    const DWORD kConstantsPerBone = 3;
}

// 0xBC1970
CGlobalObj::CGlobalObj()
{
    m_pD3D = NULL;
    m_pDevice = NULL;
    m_pEffectManager = NULL;
    m_pAudioDevice = NULL;
    m_pRenderer = NULL;
    m_pResourceMgr = NULL;
    for ( int i = 0; i < FILE_MANAGER_COUNT; ++i )
        m_apFileManager[i] = NULL;
    m_vViewDirection = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    m_bumpMapFormat = D3DFMT_UNKNOWN;
    m_dwOption1D8 = 0;
    m_nMaxSkinBones = 0;
    m_nMaxBoneInfluences = 2;
    m_dw168 = 0;
    m_dwEffectTime = 0;
    m_lSoundVolume = 0;
    m_dw174 = 0;
    m_dw1A0 = 1;
    m_bParticleOcclusionTest = 1;
    m_bOcclusionQueryAvailable = 1;
    m_bParticleRenderEnabled = 1;
    m_dw178 = 0;
    m_pBlock192 = g_globalObjPool192.Alloc();
    memset(m_pBlock192, 0, 192);
    m_pViewProjection = NULL;
    m_pView = NULL;
    m_nDetailLevel = 0;
    m_dw198 = 0;
    m_dw19C = 1;
    m_nSoundVolumeMin = -3000;
    m_nSoundVolumeMax = 0;
    m_dwProgramType = 0;
    m_dwOption1A8 = 0;
    m_dw1B8 = 2;
    m_nTextureLOD = 0;
    m_pScratchBuffer = static_cast<BYTE*>(operator new(SCRATCH_BUFFER_SIZE));
    SetScratchBuffer(m_pScratchBuffer, SCRATCH_BUFFER_SIZE);
    m_dwOption1B4 = 1;
    m_dwOption188 = 0;
    m_dwObjectLightColor = 0xFFFFFFFF;
    m_bManyCharacters = 0;
    m_bSoftwareSkinning = FALSE;
    m_pResourceMgr = new CResourceMgr;
}

// 0xBC1F90
CGlobalObj::~CGlobalObj()
{
    ReleaseRendererResources();
    if ( m_pResourceMgr )
    {
        delete m_pResourceMgr;   // slot 24, flags 1
        m_pResourceMgr = NULL;
    }
}

// 0xBC1B30
void CGlobalObj::InitDeviceCaps(IDirect3D9* pD3D, GfxDevice* pDevice, int nSkinning)
{
    m_pD3D = pD3D;
    m_pDevice = pDevice;
    g_RStateMgr.SetDevice(pDevice);           // 0xBBEA10
    g_TextureMgr.SetDevice(pDevice);          // 0xBC2280
    if ( !pDevice || !pD3D )
        return;

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    pD3D->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &m_caps);    // the adapter's
#else
    pDevice->GetDeviceCaps(&m_caps);
#endif
    BOOL bSoftwareSkinning = TRUE;
    if ( nSkinning == SKINNING_AUTO || !nSkinning )
    {
        DWORD dwConstants = m_caps.MaxVertexShaderConst;
        if ( dwConstants > kReservedShaderConstants )
            m_nMaxSkinBones = (dwConstants - kReservedShaderConstants) / kConstantsPerBone - 1;
        else
            m_nMaxSkinBones = 0;
        bSoftwareSkinning = m_caps.VertexShaderVersion < kVertexShader11 || m_nMaxSkinBones < MAX_SKIN_BONES_LOW
                            || m_caps.DeviceType == D3DDEVTYPE_SW;
    }
    if ( bSoftwareSkinning )
    {
        m_bSoftwareSkinning = TRUE;
        m_nMaxSkinBones = MAX_SKIN_BONES_LOW;
        m_nDetailLevel = 0;
    }

    if ( !m_pViewProjection )
        m_pViewProjection = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    memset(m_pViewProjection, 0, sizeof(D3DXMATRIX));
    if ( !m_pView )
        m_pView = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    memset(m_pView, 0, sizeof(D3DXMATRIX));
    CreateObjectRenderer();
    SelectBumpMapTextureFormat();
}

// 0xBC1E10
void CGlobalObj::ReleaseRendererResources()
{
    if ( m_pRenderer )
    {
        m_pRenderer->Release();
        delete m_pRenderer;
        m_pRenderer = NULL;
    }
    m_pDevice = NULL;
    m_pAudioDevice = NULL;
    for ( int i = 0; i < FILE_MANAGER_COUNT; ++i )
        m_apFileManager[i] = NULL;
    if ( m_pBlock192 )
    {
        g_globalObjPool192.Free(m_pBlock192);   // 0xBC1D10
        m_pBlock192 = NULL;
    }
    if ( m_pViewProjection )
    {
        g_matrixPool64_1112F10.Free(m_pViewProjection);
        m_pViewProjection = NULL;
    }
    if ( m_pView )
    {
        g_matrixPool64_1112F10.Free(m_pView);
        m_pView = NULL;
    }
    if ( m_pScratchBuffer )
    {
        free(m_pScratchBuffer);   // operator new is malloc in this CRT
        m_pScratchBuffer = NULL;
    }
    if ( m_pResourceMgr )
        m_pResourceMgr->Clear();
}

// 0xBC11C0
void CGlobalObj::SetDetailLevel(int nDetailLevel)
{
    m_nDetailLevel = m_bSoftwareSkinning ? 0 : nDetailLevel;
}

// 0xBC12D0
void CGlobalObj::SelectBumpMapTextureFormat()
{
    D3DDISPLAYMODE mode;
    m_pD3D->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode);
    BOOL bV8U8 = SUCCEEDED(m_pD3D->CheckDeviceFormat(m_caps.AdapterOrdinal, m_caps.DeviceType, mode.Format, 0,
                                                     D3DRTYPE_TEXTURE, D3DFMT_V8U8))
                 && (m_caps.TextureOpCaps & D3DTEXOPCAPS_BUMPENVMAP);
    BOOL bL6V5U5 = SUCCEEDED(m_pD3D->CheckDeviceFormat(m_caps.AdapterOrdinal, m_caps.DeviceType, mode.Format, 0,
                                                       D3DRTYPE_TEXTURE, D3DFMT_L6V5U5))
                   && (m_caps.TextureOpCaps & D3DTEXOPCAPS_BUMPENVMAPLUMINANCE);
    BOOL bX8L8V8U8 = SUCCEEDED(m_pD3D->CheckDeviceFormat(m_caps.AdapterOrdinal, m_caps.DeviceType, mode.Format, 0,
                                                         D3DRTYPE_TEXTURE, D3DFMT_X8L8V8U8))
                     && (m_caps.TextureOpCaps & D3DTEXOPCAPS_BUMPENVMAPLUMINANCE);
    if ( bV8U8 )
        m_bumpMapFormat = D3DFMT_V8U8;
    else if ( bL6V5U5 )
        m_bumpMapFormat = D3DFMT_L6V5U5;
    else
        m_bumpMapFormat = bX8L8V8U8 ? D3DFMT_X8L8V8U8 : D3DFMT_UNKNOWN;
}

// 0xBC13D0. A failed allocation of the renderer gives FALSE (the original calls its slot 1 on NULL).
BOOL CGlobalObj::CreateObjectRenderer()
{
    if ( m_pRenderer )
    {
        delete m_pRenderer;
        m_pRenderer = NULL;
    }
    m_pRenderer = new CObjRendererVS;   // 0x140 bytes (NULL when the allocation fails)
    if ( !m_pRenderer )
        return FALSE;
    if ( m_pRenderer->Create() )
        return TRUE;
    delete m_pRenderer;
    m_pRenderer = NULL;
    return FALSE;
}

// 0xBBDA80 (the thunk loading ECX = &g_GlobalObj; the body 0xBC1490 is a chunk of it)
void CGlobalObj::AdvanceFrameClock(int nElapsedMs)
{
    ++m_dwOption188;   // the frame counter
    if (m_pAudioDevice)
        static_cast<CDxSound*>(m_pAudioDevice)->CommitDeferredSettings();   // 0xBF7980 (non-virtual)

    if (nElapsedMs < 0)
    {
        nElapsedMs = 0;
        m_dw168 = 0;
    }
    m_dw168 += nElapsedMs;
    m_dwOption1D8 = nElapsedMs;
    m_dwEffectTime = 0;
    if ((int)m_dw168 >= 50)
    {
        m_dwEffectTime = (DWORD)(int)((double)(int)m_dw168 / 50.0);
        m_dw168 -= 50 * m_dwEffectTime;
    }
}

// 0xBC1690
int CGlobalObj::SetViewProjectionMatrices(const D3DXMATRIX* pView, const D3DXMATRIX* pProjection)
{
    if ( m_pEffectManager )
    {
        m_pEffectManager->SetViewMatrix(pView);
        m_pEffectManager->SetProjectionMatrix(pProjection);
    }
    g_RStateMgr.m_pTransformCache->matView = *pView;
    g_RStateMgr.SetTransform(D3DTS_VIEW, pView);
    g_RStateMgr.m_pTransformCache->matProjection = *pProjection;
    g_RStateMgr.SetTransform(D3DTS_PROJECTION, pProjection);
    *m_pView = *pView;
    D3DXMatrixMultiply(m_pViewProjection, pView, pProjection);   // through the thunk 0xAA37F1
    return 0;
}

// 0xBC1FC0
void CGlobalObj::SetTextureLOD(int nLOD)
{
    if ( !m_pResourceMgr )
        return;
    m_nTextureLOD = nLOD;
    // The texture primitives (kind 4; the inlined accessor 0xBE7CB0).
    CResourceMgr::ResourceCache& textures = m_pResourceMgr->m_primCache[4];
    for ( CResourceMgr::ResourceCache::iterator it = textures.begin(); it != textures.end(); ++it )
        static_cast<CPrimTexture*>(it->second)->m_runtime.SetLOD(nLOD);   // 0xB87510
}

// 0xBC11F0
void CGlobalObj::SetOption19C(DWORD dwValue)
{
    if ( m_dw19C == dwValue )
        return;
    m_dw19C = dwValue;
    if ( m_pResourceMgr )
        m_pResourceMgr->NotifyAllRegisteredObjects();
}
