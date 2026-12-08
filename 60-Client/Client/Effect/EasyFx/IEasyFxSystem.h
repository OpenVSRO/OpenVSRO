#pragma once

#include <windows.h>
#include <d3dx9math.h>          // D3DXMATRIX

#include "BSLib/PoolStl.h"      // LString

struct IEasyFxEffect;

// IEasyFxSystem (RTTI .?AUIEasyFxSystem@@ -> a struct; vftable 0x00E0EC7C, 6 __purecall slots). The
// interface the game holds the EasyFx library by (InitializeEasyFx hands it out; CGlobalObj keeps it as
// its effect manager): device objects, effect creation, the camera matrices, shut-down. Abstract root,
// no base, a bare 4-byte vptr (its standalone constructor 0xC8E780 is dead). The one implementation is
// CEFSystem (g_EFSystem, 0x01119E14).
struct IEasyFxSystem
{
    // slot 0: the device was reset: create the dynamic geometry buffers of the effect renderer
    // (CObjRenderer::RestoreDeviceObjects).
    virtual void RestoreDeviceObjects() = 0;
    // slot 1: the device is lost: release them (CObjRenderer::InvalidateDeviceObjects).
    virtual void InvalidateDeviceObjects() = 0;
    // slot 2: start the effect file *pPath; the running effect goes to *ppEffect (NULL when none could
    // be made). FALSE only for a NULL ppEffect.
    virtual bool CreateEffect(const LString* pPath, IEasyFxEffect** ppEffect) = 0;
    // slots 3 / 4: the view / projection matrix of the frame (CGlobalObj::SetViewProjectionMatrices).
    virtual void SetViewMatrix(const D3DXMATRIX* pView) = 0;
    virtual void SetProjectionMatrix(const D3DXMATRIX* pProjection) = 0;
    // slot 5: release every running effect, the cached effect files and resources and the pools.
    virtual void Shutdown() = 0;
};

C_ASSERT(sizeof(IEasyFxSystem) == 4);
