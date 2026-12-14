#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>     // IDirect3DTexture9, IDirect3DSurface9

// CBufRender (RTTI .?AVCBufRender@@, vftable 0xDE4814, 1 slot). Root, no base. Renders into an
// off-screen texture surface, saving/restoring the device's render target and depth/stencil. sizeof
// 0x28 (CIFQuickPartySlot's constructor allocates it with operator new(0x28)).
class CBufRender
{
public:
    // 0x9ED940: install the vftable and zero the nine data DWORDs.
    CBufRender();

    // 0x9EDAD0 (slot 0 scalar deleting destructor 0x9EDD40): the ordinary destructor reinstalls the
    // vftable and then tail-calls ReleaseResources. The scalar deleting thunk additionally frees this
    // via j__free (0xB42C7C) when its flags bit 0 is set and returns the original this.
    virtual ~CBufRender();

    // 0x9EDAE0: create the cx x cy render-target texture (one level, D3DFMT_X1R5G5B5, default pool)
    // and a matching D16 depth/stencil surface (the back buffer's multisample type, quality 1, no
    // discard). 0 when either fails (the texture is released again when the depth surface fails).
    int Create(UINT cx, UINT cy);

    // 0x9EDB60: begin rendering into the texture surface. Requires m_pTexture and m_pDepthSurface
    // (returns 0 if either is null). When oldSceneState is nonzero it first ends the current scene
    // (strict: any nonzero EndScene result returns 0). Marks rendering active, acquires the texture's
    // level-0 surface, saves the device's current target/depth, binds its own targets, begins a scene,
    // and clears only when BeginScene succeeds (signed result >= 0). Returns 1 after setup regardless
    // of intermediate graphics failures. See CL bugs for the preserved no-rollback behaviour.
    int BeginRendering(int oldSceneState);

    // 0x9EDC90: end rendering. Returns 0 if inactive or if EndScene returns nonzero (which exits
    // before any restore/release). Otherwise restores the saved target/depth, releases the three
    // temporary surface references, optionally resumes the old scene, clears both flags, returns 1.
    int EndRendering();

    // 0x9ED970: destructor cleanup tail (also the owners' device-lost path): asserts that no rendering
    // is active, releases the texture and the depth/stencil surface. Always 1.
    int ReleaseResources();

public:
    IDirect3DTexture9* m_pTexture;     // +0x04  render source texture (persistent; owner unresolved)
    IDirect3DSurface9* m_pSurface;     // +0x08  acquired level-0 surface of m_pTexture
    IDirect3DSurface9* m_pDepthSurface; // +0x0C  depth/stencil target (persistent; owner unresolved)
    int                m_field10;      // +0x10  zeroed by ctor; meaning unresolved
    int                m_field14;      // +0x14  zeroed by ctor; meaning unresolved
    int                m_blRendering;  // +0x18  4-byte "rendering active" flag (assert spelling m_blRendering)
    int                m_blOldRendring; // +0x1C  4-byte "resume old scene" flag (assert spelling, incl. typo)
    IDirect3DSurface9* m_pSavedTarget; // +0x20  saved device render target 0
    IDirect3DSurface9* m_pSavedDepth;  // +0x24  saved device depth/stencil surface
};

C_ASSERT(offsetof(CBufRender, m_pTexture) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CBufRender, m_pSurface) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CBufRender, m_pDepthSurface) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CBufRender, m_field10) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CBufRender, m_field14) == (sizeof(void*) == 8 ? 36 : 0x14));
C_ASSERT(offsetof(CBufRender, m_blRendering) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CBufRender, m_blOldRendring) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(offsetof(CBufRender, m_pSavedTarget) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CBufRender, m_pSavedDepth) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(sizeof(CBufRender) == (sizeof(void*) == 8 ? 64 : 0x28));
