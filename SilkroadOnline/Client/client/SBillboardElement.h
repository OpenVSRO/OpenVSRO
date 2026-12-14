#pragma once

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
    IDirect3DBaseTexture9* pTextureFirst;   // +0x2C first draw: modulated by the colour's alpha only
    IDirect3DBaseTexture9* pTextureSecond;  // +0x30 second draw: modulated by the whole colour
};
C_ASSERT(sizeof(SBillboardElement) == (sizeof(void*) == 8 ? 64 : 0x34));
C_ASSERT(offsetof(SBillboardElement, fOffsetX)       == 0x00);
C_ASSERT(offsetof(SBillboardElement, fOffsetY)       == 0x04);
C_ASSERT(offsetof(SBillboardElement, dw08)           == 0x08);
C_ASSERT(offsetof(SBillboardElement, fWidth)         == 0x0C);
C_ASSERT(offsetof(SBillboardElement, fHeight)        == 0x10);
C_ASSERT(offsetof(SBillboardElement, dw14)           == 0x14);
C_ASSERT(offsetof(SBillboardElement, vPosition)      == 0x18);
C_ASSERT(offsetof(SBillboardElement, fScaledWidth)   == 0x24);
C_ASSERT(offsetof(SBillboardElement, fScaledHeight)  == 0x28);
C_ASSERT(offsetof(SBillboardElement, pTextureFirst) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(SBillboardElement, pTextureSecond) == (sizeof(void*) == 8 ? 56 : 0x30));
