#pragma once

#include <windows.h>
#include <d3d9.h>                 // D3DLIGHT9, IDirect3DTexture9, IDirect3DBaseTexture9
#include <d3dx9math.h>            // D3DXMATRIX
#include "BSLib/PoolStl.h"        // LVector
#include "SRenderItem.h"

class ICompoundObj;
class IVisibleChecker;
class CEffectParticle;

// IObjRenderer (RTTI .?AVIObjRenderer@@, type descriptor 0xED8FCC, vftable 0xE0D8A4). Abstract object
// renderer interface, no base. The vftable has 36 slots: slot 0 is the (virtual) scalar deleting
// destructor, slots 1..35 are pure virtual operations (every entry is __purecall 0xB436FD). Their
// signatures are recovered from the concrete owners CObjRenderer (vftable 0xE0D93C) and CObjRendererVS
// (vftable 0xE0BC74). The object is a bare vptr (sizeof 4).
class IObjRenderer
{
public:
    // 0xC40FD0: install the IObjRenderer vftable. Dead in the binary (no callers); provided so the
    // interface is constructible by derived classes — the compiler emits the same vptr install.
    IObjRenderer();
    // slot 0: scalar deleting destructor (0xC41380); the ordinary destructor body is 0xC41370 and only
    // restores the vptr (no cleanup). Virtual so slot 0 holds the deleting-destructor thunk.
    virtual ~IObjRenderer();

    virtual BOOL Create() = 0;                                                            // slot 1
    virtual void Release() = 0;                                                           // slot 2
    virtual void ResetAlphaTestState() = 0;                                               // slot 3
    virtual void RenderItems(int nCount, const LVector<SRenderItem>::Type* pItems) = 0;   // slot 4
    virtual void RenderQueue() = 0;                                                       // slot 5
    virtual void ResetQueue() = 0;                                                        // slot 6
    virtual void InvalidateDeviceObjects() = 0;                                           // slot 7
    virtual BOOL RestoreDeviceObjects() = 0;                                              // slot 8
    virtual IDirect3DTexture9* GetEnvironmentTexture(int nIndex) = 0;                     // slot 9
    virtual void QueueRenderItem(ICompoundObj* pModel, const D3DXMATRIX* pWorldMatrix) = 0;  // slot 10
    virtual void ApplyTextureTransform(int nStage) = 0;                                   // slot 11
    virtual D3DXMATRIX* GetMatrixE4() = 0;                                                // slot 12
    virtual void QueueVisibilityCheck(CEffectParticle* pParticle) = 0;                    // slot 13
    virtual void SetFog(float fStart, float fEnd, float fDensity) = 0;                    // slot 14
    virtual void SetHeightFog(float fBottom, float fTop, float fScale, float fStrength) = 0;  // slot 15
    virtual void ResetRenderStates() = 0;                                                 // slot 16
    virtual void SetLight(const D3DLIGHT9* pLight) = 0;                                   // slot 17
    virtual void SetScreenQuad(const RECT* pRect) = 0;                                    // slot 18
    virtual void UpdateVisibilityChecks(DWORD dwElapsed) = 0;                             // slot 19
    virtual void ClearTexture() = 0;                                                      // slot 20
    virtual void RenderObjectWithoutTranslation(ICompoundObj* pModel) = 0;                // slot 21
    virtual void RenderScaledObject(ICompoundObj* pModel, float fScale, D3DCOLOR dwBlendColor) = 0;  // slot 22
    virtual void RenderObject(ICompoundObj* pModel) = 0;                                  // slot 23
    virtual void RenderUnlitObject(ICompoundObj* pModel) = 0;                             // slot 24
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight) = 0;                        // slot 25
    virtual void SetPointLight(const D3DLIGHT9* pLight) = 0;                              // slot 26
    virtual IVisibleChecker* GetVisibleChecker() = 0;                                     // slot 27
    virtual int  GetRenderMode() = 0;                                                     // slot 28
    virtual DWORD GetRenderOption() = 0;                                                  // slot 29
    virtual void SetRenderOption(DWORD dwOption) = 0;                                     // slot 30
    virtual LVector<SRenderItem>::Type* GetQueuedObjects() = 0;                           // slot 31
    virtual int  GetQueuedObjectCount() = 0;                                              // slot 32
    virtual void BeginOverlayPass(IDirect3DBaseTexture9* pTexture) = 0;                   // slot 33
    virtual void EndOverlayPass() = 0;                                                    // slot 34
    virtual void RenderObjectEffects(ICompoundObj* pModel) = 0;                           // slot 35
};

C_ASSERT(sizeof(IObjRenderer) == 4);
