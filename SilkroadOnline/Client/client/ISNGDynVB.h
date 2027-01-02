#pragma once

#include <d3d9.h>   // GfxVertexBuffer
#include "client/renderer/GfxBuffer.h"

// ISNGDynVB: the dynamic vertex-buffer ring at 0xEECD74 that the interface/font draws append their
// pre-transformed vertices to (RTTI unknown, unported). Only two vtable entry points are reached:
// GetVertexBuffer (+0x14) and AppendVertices (+0x18, copies `bytes` and returns the base vertex index).
// Shared by CNGFontCharManager and CIFWnd.
struct ISNGDynVB
{
    struct Vtbl
    {
        void* slots0to4[5];                                                 // +0x00..+0x13
        GfxVertexBuffer* (__thiscall* GetVertexBuffer)(ISNGDynVB*);  // +0x14
        int (__thiscall* AppendVertices)(ISNGDynVB*, const void* src, unsigned bytes, int* outBase); // +0x18
    };
    Vtbl* vtbl;
};
extern ISNGDynVB* g_pFontDynVB_EECD74;    // 0xEECD74
