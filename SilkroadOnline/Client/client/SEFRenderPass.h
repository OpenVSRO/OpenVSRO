#pragma once

#include "client/renderer/GfxTypes.h"
#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                       // IDirect3DTexture9

#include "BSLib/PoolStl.h"
#include "SEFRenderBatch.h"

// SEFRenderPass (no RTTI; 0x18, the stride of CEFEffect::m_renderPasses). The elements of an effect
// that draw with one texture, split into batches by render states (CEFEffect::BuildRenderBatches).
// A mesh pass writes the depth buffer.
struct SEFRenderPass
{
    GfxTexture*              pTexture;   // +0x00 CEFElement::m_pTexture of its elements
    BYTE                            bZWrite;    // +0x04 a pass of depth-writing meshes
    LVector<SEFRenderBatch>::Type   batches;    // +0x08
};
