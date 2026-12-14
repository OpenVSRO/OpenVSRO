#pragma once

// SShadowSlot: one of the ten character-shadow slots of SWorld (SWorld::m_pShadowSlots, made by
// OnDeviceCreated 0x9EFC60 as new SShadowSlot[10]; no RTTI, the name is ours; DynamicShadow.cpp).
// SWorld::RenderObjectShadowTargets (slot 25, 0xA17AB0) fills one slot per shadow-casting object of the
// frame: the light's view of the object, its frustum, and the object drawn into the 96x96 shadow map
// then copied into the slot's 32x32 texture (made by SetOption 2). RenderObjectShadowDecals (slot 24,
// 0xA182F0) projects the slots' textures onto the terrain (RenderShadowSlotDecal 0x9F35F0).

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>  // D3DXVECTOR3 / D3DXMATRIX

class CFrustum;

struct SShadowSlot
{
    // 0x9EFC40
    SShadowSlot()
        : fDistance(0.0f), pFrustum(NULL), pTexture(NULL), dwObjectId(0)
    {
    }

    D3DXVECTOR3         vLightOffset;   // +0x00 the light's place from the object's centre (h / 3 up)
    float               fDistance;      // +0x0C the light's distance (its horizontal one when over 1)
    D3DXMATRIX          matView;        // +0x10 the light looking at the object's centre
    D3DXMATRIX          matViewProj;    // +0x50 matView * the orthographic h x h projection (1 .. 10000)
    CFrustum*           pFrustum;       // +0x90 from the resource manager (OnDeviceCreated / OnDeviceDeleted)
    IDirect3DTexture9*  pTexture;       // +0x94 the 32x32 shadow texture (SetOption 2)
    DWORD               dwObjectId;     // +0x98 the object the slot holds this frame
};

C_ASSERT(FIELD_OFFSET(SShadowSlot, fDistance)   == 0x0C);
C_ASSERT(FIELD_OFFSET(SShadowSlot, matView)     == 0x10);
C_ASSERT(FIELD_OFFSET(SShadowSlot, matViewProj) == 0x50);
C_ASSERT(FIELD_OFFSET(SShadowSlot, pFrustum)    == 0x90);
C_ASSERT(FIELD_OFFSET(SShadowSlot, pTexture) == (sizeof(void*) == 8 ? 152 : 0x94));
C_ASSERT(FIELD_OFFSET(SShadowSlot, dwObjectId) == (sizeof(void*) == 8 ? 160 : 0x98));
C_ASSERT(sizeof(SShadowSlot) == (sizeof(void*) == 8 ? 168 : 156));
