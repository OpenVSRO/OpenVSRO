#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>
#include <d3dx9math.h>
#include "BSLib/PoolStl.h"        // LVector / LList
#include "IObjRenderer.h"
#include "SRenderItem.h"
#include "SIFColorVertex.h"       // the XYZRHW|DIFFUSE vertex of the screen quad
#include "CVisibleChecker.h"
#include "CIBDynamic.h"

class CVBDynamic;
class CPrimTexture;
class CEffectParticle;
class ICompoundObj;
class CRTGeometry;
class CRTModDriver;
class CResObject;

// CObjRenderer (RTTI .?AVCObjRenderer@@, vftable 0xE0D93C, 39 slots) : public IObjRenderer. The object
// renderer base of the object engine (source objengine/ObjRenderer.cpp): it owns the dynamic vertex /
// index buffers the object passes stream into, the render queue of models, the screen quad, the
// occlusion test of the flare particles (CVisibleChecker), the two sphere-map environment textures and
// their texture matrix. Its only concrete derived class is CObjRendererVS (0x140), the vertex-shader
// renderer CGlobalObj creates; CObjRenderer leaves the lighting / fog / per-object draws pure and adds
// three pure slots of its own (36..38). sizeof 0xF0 (CObjRendererVS's first member is at +0xF0).
class CObjRenderer : public IObjRenderer
{
public:
    enum
    {
        ENV_TEXTURE_COUNT        = 2,
        INITIAL_QUEUE_SIZE       = 100,
        VISIBILITY_TEST_INTERVAL = 500,       // ms between two occlusion queries of the particles

        OBJECT_VB_FVF            = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1,   // 0x112
        OBJECT_VB_STRIDE         = 32,
        OBJECT_VB_CAPACITY       = 30000,
        TEXTURED_VB_FVF          = D3DFVF_XYZ | D3DFVF_TEX1,                   // 0x102
        TEXTURED_VB_STRIDE       = 20,
        TEXTURED_VB_CAPACITY     = 10000,
        INDEX_BUFFER_CAPACITY    = 90000,

        SCREEN_QUAD_COLOR        = 0x7F000000  // half-transparent black
    };

    // The material flags ApplyMaterialFlags / RestoreMaterialFlags / ApplyColorBlend read.
    enum
    {
        MTRL_TWO_SIDED          = 0x00000001,  // cull none
        MTRL_SPECULAR           = 0x00000004,
        MTRL_SELF_LIT_AT_NIGHT  = 0x00000008,  // unlit while CGlobalObj's night option (+0x1A8) is on
        MTRL_ALPHA_TEST         = 0x00000200,
        MTRL_MODULATE2X         = 0x00001000,
        MTRL_NO_ALPHA_TEST      = 0x20000000,  // overrides MTRL_ALPHA_TEST
        MTRL_FACTOR_ALPHA_ONLY  = 0x40000000   // blended alpha = the texture factor's alpha
    };

    CObjRenderer();                                                                       // 0xC435E0
    virtual ~CObjRenderer();                                                              // 0xC42160 (scalar deleting 0xC42280)

    virtual BOOL Create();                                                                // slot 1  0xC42FF0
    virtual void Release();                                                               // slot 2  0xC41F20
    virtual void ResetAlphaTestState();                                                   // slot 3  0xC42860
    virtual void RenderItems(int nCount, const LVector<SRenderItem>::Type* pItems);       // slot 4  0xC414A0
    virtual void RenderQueue();                                                           // slot 5  0xC41420
    virtual void ResetQueue();                                                            // slot 6  0xC41100
    virtual void InvalidateDeviceObjects();                                               // slot 7  0xC41010
    virtual BOOL RestoreDeviceObjects();                                                  // slot 8  0xC41A40
    virtual IDirect3DTexture9* GetEnvironmentTexture(int nIndex);                         // slot 9  0xC41090
    virtual void QueueRenderItem(ICompoundObj* pModel, const D3DXMATRIX* pWorldMatrix);   // slot 10 0xC43040
    virtual void ApplyTextureTransform(int nStage);                                       // slot 11 0xC413C0
    virtual D3DXMATRIX* GetMatrixE4();                                                    // slot 12 0xBF76D0
    virtual void QueueVisibilityCheck(CEffectParticle* pParticle);                        // slot 13 0xC430C0
    // slots 14 / 15 / 17 pure (SetFog / SetHeightFog / SetLight)
    virtual void ResetRenderStates();                                                     // slot 16 0xC42E40
    virtual void SetScreenQuad(const RECT* pRect);                                        // slot 18 0xC41530
    virtual void UpdateVisibilityChecks(DWORD dwElapsed);                                 // slot 19 0xC43100
    virtual void ClearTexture();                                                          // slot 20 0xC42220 (empty)
    virtual void RenderObjectWithoutTranslation(ICompoundObj* pModel);                    // slot 21 0xC42230 (empty)
    // slot 22 pure (RenderScaledObject)
    virtual void RenderObject(ICompoundObj* pModel);                                      // slot 23 0xC42210 (empty)
    // slots 24..26 pure (RenderUnlitObject / SetDirectionalLight / SetPointLight)
    virtual IVisibleChecker* GetVisibleChecker();                                         // slot 27 0xBF76E0
    virtual int  GetRenderMode();                                                         // slot 28 0xC40FE0
    virtual DWORD GetRenderOption();                                                      // slot 29 0xC40FF0
    virtual void SetRenderOption(DWORD dwOption);                                         // slot 30 0xC41000
    virtual LVector<SRenderItem>::Type* GetQueuedObjects();                               // slot 31 0xBF7700
    virtual int  GetQueuedObjectCount();                                                  // slot 32 0xBF76F0
    // slots 33..35 pure (BeginOverlayPass / EndOverlayPass / RenderObjectEffects)

    // New pure slots (called by the base: RestoreDeviceObjects, RenderQueue, RenderItems).
    virtual void ResetShaderConstants() = 0;                                              // slot 36
    virtual void RenderQueuedObjects() = 0;                                               // slot 37
    virtual void RenderObjects(int nCount, const LVector<SRenderItem>::Type* pItems) = 0; // slot 38

    // 0xC41620: bind the index buffer to the device unless it is the bound one.
    void BindIndexBuffer(IIndexBuffer<unsigned short>* pIndexBuffer);
    // 0xC437D0 (RenderObjects, before a model with a modifier driver): the stage tokens of the CRTMod*
    // passes start again at 0.
    static void ResetRenderPassCounter();

protected:
    // 0xC42420: load the two sphere-map environment textures and build their texture matrix (only
    // with the data file manager).
    void LoadEnvironmentTextures();
    // 0xC410C0: delete the environment textures.
    void ReleaseEnvironmentTextures();

    // The render-state helpers of the CObjRendererVS mesh passes (static in ObjRenderer.cpp).
    // 0xC428C0: blend the next draws with dwColor (alpha) unless it is opaque black 0xFF000000.
    static void ApplyColorBlend(D3DCOLOR dwColor, DWORD dwMaterialFlags);
    // 0xC429F0: undo ApplyColorBlend.
    static void RestoreColorBlend(D3DCOLOR dwColor);
    // 0xC42A60: the render states of the material flags.
    static void ApplyMaterialFlags(DWORD dwMaterialFlags);
    // 0xC42B40: undo ApplyMaterialFlags.
    static void RestoreMaterialFlags(DWORD dwMaterialFlags);

public:
    CVBDynamic*                     m_pObjectVB;            // +0x04 XYZ|NORMAL|TEX1 (32 B) x 30000
    CVBDynamic*                     m_pTexturedVB;          // +0x08 XYZ|TEX1 (20 B) x 10000
    CIBDynamic<unsigned short>*     m_pIndexBuffer;         // +0x0C 90000 indices
    int                             m_n10;                  // +0x10 -1 (CObjRendererVS: 0)
    BOOL                            m_bPointLight;          // +0x14 (CObjRendererVS::SetPointLight)
    int                             m_nQueuedCount;         // +0x18 the items of m_queue in use
    LVector<SRenderItem>::Type      m_queue;                // +0x1C its size is the capacity (doubles)
    SIFColorVertex                  m_aScreenQuad[4];       // +0x2C triangle strip (SetScreenQuad)
    LList<CEffectParticle*>::Type   m_visibilityQueue;      // +0x7C flare particles to occlusion-test
    CVisibleChecker                 m_visibleChecker;       // +0x88
    DWORD                           m_dwVisibilityElapsed;  // +0xA4 ms since the last test (500)
    CPrimTexture*                   m_apEnvTexture[ENV_TEXTURE_COUNT];  // +0xA8 sphere maps
    BOOL                            m_bEnvTexturesLoaded;   // +0xB0
    D3DXMATRIX*                     m_pEnvTextureMatrix;    // +0xB4 matrix-pool block
    // +0xB8..+0xE0: the per-object state of the CObjRendererVS passes.
    DWORD                           m_dwSavedFogEnable;     // +0xB8 1; D3DRS_FOGENABLE while RenderObjects runs
    CRTGeometry*                    m_pCurrentGeometry;     // +0xBC the geometry being drawn
    CResObject*                     m_pCurrentGeometryResource; // +0xC0 its resource (m_pCurrentGeometry->m_resource)
    ICompoundObj*                   m_pCurrentObject;       // +0xC4 the model being drawn
    const D3DXMATRIX*               m_pItemWorldMatrix;     // +0xC8 the queue item's world matrix (NULL: the
                                                            //       model's; not set by the constructor)
    CRTModDriver*                   m_pModDriver;           // +0xCC the model's modifier driver (slot 72)
    DWORD                           m_dwGeometryKey;        // +0xD0 the key of m_pCurrentGeometry in the model
    DWORD                           m_dwModifierFlags;      // +0xD4 4096 at the start of a mesh pass
    IIndexBuffer<unsigned short>*   m_pBoundIndexBuffer;    // +0xD8 BindIndexBuffer's cache
    D3DXMATRIX*                     m_pObjectWorldMatrix;   // +0xDC matrix-pool block (freed by CObjRendererVS::Release)
    BOOL                            m_bPointLightDisabled;  // +0xE0 the model's +0x1EC byte: the point-light
                                                            //       shaders fall back to the directional ones
    D3DXMATRIX*                     m_pMatrixE4;            // +0xE4 matrix-pool block of CObjRendererVS (slot 12)
    int                             m_nRenderMode;          // +0xE8 1 with the height fog
    DWORD                           m_dwRenderOption;       // +0xEC 0 field / 1 dungeon (SWorld)
};

C_ASSERT(offsetof(CObjRenderer, m_pObjectVB) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CObjRenderer, m_pIndexBuffer) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CObjRenderer, m_n10) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CObjRenderer, m_nQueuedCount) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CObjRenderer, m_queue) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(offsetof(CObjRenderer, m_aScreenQuad) == (sizeof(void*) == 8 ? 72 : 0x2C));
C_ASSERT(offsetof(CObjRenderer, m_visibilityQueue) == (sizeof(void*) == 8 ? 152 : 0x7C));
C_ASSERT(offsetof(CObjRenderer, m_visibleChecker) == (sizeof(void*) == 8 ? 168 : 0x88));
C_ASSERT(offsetof(CObjRenderer, m_dwVisibilityElapsed) == (sizeof(void*) == 8 ? 208 : 0xA4));
C_ASSERT(offsetof(CObjRenderer, m_apEnvTexture) == (sizeof(void*) == 8 ? 216 : 0xA8));
C_ASSERT(offsetof(CObjRenderer, m_bEnvTexturesLoaded) == (sizeof(void*) == 8 ? 232 : 0xB0));
C_ASSERT(offsetof(CObjRenderer, m_pEnvTextureMatrix) == (sizeof(void*) == 8 ? 240 : 0xB4));
C_ASSERT(offsetof(CObjRenderer, m_pCurrentObject) == (sizeof(void*) == 8 ? 272 : 0xC4));
C_ASSERT(offsetof(CObjRenderer, m_pBoundIndexBuffer) == (sizeof(void*) == 8 ? 304 : 0xD8));
C_ASSERT(offsetof(CObjRenderer, m_pObjectWorldMatrix) == (sizeof(void*) == 8 ? 312 : 0xDC));
C_ASSERT(offsetof(CObjRenderer, m_pMatrixE4) == (sizeof(void*) == 8 ? 328 : 0xE4));
C_ASSERT(offsetof(CObjRenderer, m_nRenderMode) == (sizeof(void*) == 8 ? 336 : 0xE8));
C_ASSERT(offsetof(CObjRenderer, m_dwRenderOption) == (sizeof(void*) == 8 ? 340 : 0xEC));
C_ASSERT(sizeof(CObjRenderer) == (sizeof(void*) == 8 ? 344 : 0xF0));
