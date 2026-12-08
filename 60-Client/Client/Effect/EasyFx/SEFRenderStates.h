#pragma once

#include <windows.h>
#include <stddef.h>

// SEFRenderStates (no RTTI; 9 DWORDs). The render states of an effect node: cull mode, blend factors
// and the colour / alpha stage of texture stage 0. A stored object keeps one (SEFRenderData), its
// effect's render batches copy it (CEFEffect::BuildRenderBatches) and set it on the device.
// Defaults {3, 5, 6, 2, 0, 2, 2, 0, 2} (SEFRenderData::Reset 0xCBCEB0, CEFEffect 0xCA9DE0).
struct SEFRenderStates
{
    DWORD dwCullMode;   // +00 D3DRS_CULLMODE (3 = CCW)
    DWORD dwSrcBlend;   // +04 D3DRS_SRCBLEND (5 = SRCALPHA)
    DWORD dwDestBlend;  // +08 D3DRS_DESTBLEND (6 = INVSRCALPHA)
    DWORD dwColorArg1;  // +0C D3DTSS_COLORARG1 (2 = TEXTURE)
    DWORD dwColorArg2;  // +10 D3DTSS_COLORARG2 (0 = DIFFUSE)
    DWORD dwColorOp;    // +14 D3DTSS_COLOROP (2 = SELECTARG1)
    DWORD dwAlphaArg1;  // +18 D3DTSS_ALPHAARG1
    DWORD dwAlphaArg2;  // +1C D3DTSS_ALPHAARG2
    DWORD dwAlphaOp;    // +20 D3DTSS_ALPHAOP

    void SetDefaults()
    {
        dwCullMode = 3;
        dwSrcBlend = 5;
        dwDestBlend = 6;
        dwColorOp = 2;
        dwColorArg1 = 2;
        dwColorArg2 = 0;
        dwAlphaOp = 2;
        dwAlphaArg1 = 2;
        dwAlphaArg2 = 0;
    }
};

C_ASSERT(offsetof(SEFRenderStates, dwColorArg1) == 0x0C);
C_ASSERT(offsetof(SEFRenderStates, dwAlphaOp)   == 0x20);
C_ASSERT(sizeof(SEFRenderStates) == 0x24);
