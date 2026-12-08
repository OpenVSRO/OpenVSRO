#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>   // D3DXMATRIX

class ICompoundObj;

// SRenderItem: one entry of an object renderer queue (CObjRenderer::m_queue, and the {NULL, model}
// queues SWorld hands to IObjRenderer::RenderItems): the world matrix to draw the model with
// (CObjRendererVS::RenderObjects; NULL, the model's own transform, at every call in the client) and the
// model.
struct SRenderItem
{
    const D3DXMATRIX* pWorldMatrix;   // +0x00
    ICompoundObj*     pModel;         // +0x04
};

C_ASSERT(sizeof(SRenderItem) == 8);
C_ASSERT(offsetof(SRenderItem, pModel) == 4);
