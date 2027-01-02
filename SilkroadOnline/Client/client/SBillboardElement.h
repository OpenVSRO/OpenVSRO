#pragma once

#include "client/renderer/GfxTypes.h"
#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3DBaseTexture9
#include <d3dx9math.h>       // D3DXVECTOR3

// SBillboardElement (no RTTI; name ours): one quad of a CIOBillboard (its m_elements vector, 52-byte
// elements). The producers (CIDamageText) fill the local offset / size and the two textures;
// CIOBillboard::UpdateBillboardElements derives the scaled world fields from them.
struct SBillboardElement
{
    // 0xA62340: centre a quad of vSize.x by vSize.y on the origin (offset = -size / 2); vSize.z (the
    // digit spacing of the CIDamageText size tables) is not read.
    void SetCenteredRect(const D3DXVECTOR3& vSize);
    // 0xA623D0: every field 0.
    SBillboardElement();

    float                  fOffsetX;        // +0x00 offset of the quad from the billboard origin (x scale applies)
    float                  fOffsetY;        // +0x04 (y scale applies)
    DWORD                  dw08;            // +0x08 never touched by CIOBillboard
    float                  fWidth;          // +0x0C quad size before scaling
    float                  fHeight;         // +0x10
    DWORD                  dw14;            // +0x14 never touched by CIOBillboard
    D3DXVECTOR3            vPosition;       // +0x18 origin + the scaled offset (UpdateBillboardElements)
    float                  fScaledWidth;    // +0x24 fWidth * the x scale
    float                  fScaledHeight;   // +0x28 fHeight * the y scale
    GfxBaseTexture* pTextureFirst;   // +0x2C first draw: modulated by the colour's alpha only
    GfxBaseTexture* pTextureSecond;  // +0x30 second draw: modulated by the whole colour
};
