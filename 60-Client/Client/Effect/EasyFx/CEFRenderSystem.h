#pragma once

#include <windows.h>
#include <d3d9.h>                 // D3DPRIMITIVETYPE, IDirect3DBaseTexture9
#include <stddef.h>

#include "SEFRenderStates.h"   // the one-shot render-state block ApplyRenderStates pushes

// CEFRenderSystem (RTTI .?AVCEFRenderSystem@@, vftable 0xE0F66C, 1 slot; sizeof 0x1C). A batched quad/
// triangle renderer for the effect engine: geometry is appended into shared CPU staging buffers and
// flushed through a shared dynamic vertex/index buffer with FVF 0x142 (XYZ|DIFFUSE|TEX1). Leaf class,
// no base. A single process-wide instance, g_EFRenderSystem (0x1119EB4). One class per file.

// The streamed vertex (FVF 0x142: XYZ | DIFFUSE | TEX1, 24 bytes).
struct SEFVertex
{
    float x, y, z;   // +0x00
    DWORD color;     // +0x0C  D3DFVF_DIFFUSE
    float u, v;      // +0x10  D3DFVF_TEX1
};
C_ASSERT(sizeof(SEFVertex) == 24);


class CEFRenderSystem
{
public:
    // 0xCAF720: install the vftable and zero the six data DWORDs.
    CEFRenderSystem();

    // 0xCAF740 (slot 0 scalar deleting destructor 0xCAF860): reinstall the vftable; the deleting
    // thunk additionally frees via free when its flags bit 0 is set. The one instance is a static
    // global, so the free path is never taken in practice.
    virtual ~CEFRenderSystem();

    // 0xCAF750: set the stage-0 texture used by the next batch.
    void SetTexture(IDirect3DBaseTexture9* pTexture);

    // 0xCAF760: set the one-shot render-state block applied on the next Flush (cleared after apply).
    void SetRenderStates(const SEFRenderStates* pStates);

    // 0xCAF770: store the render mode. quirk: this class writes it but never reads it.
    void SetRenderMode(DWORD dwMode);

    // 0xCAF880: start a batch - reset the queue counters, set FVF 0x142 (cached) and bind the shared
    // dynamic vertex/index buffers.
    void BeginRender();

    // 0xCAF900: push the pending texture (cached) and the one-shot render-state block to the device,
    // then clear the block.
    void ApplyRenderStates();

    // 0xCAFA70: upload the staged geometry into the dynamic buffers and draw it, then reset counters.
    void Flush();

    // 0xCAFBC0: append vertices and indices to the staging buffers (flushing first when the primitive
    // type changes or the per-batch cap would overflow). Returns the vertex count. The appended
    // indices are rebased by the low word of the current queued-vertex count.
    int AppendGeometry(D3DPRIMITIVETYPE primType, const SEFVertex* pVerts, int nVerts,
                       const WORD* pIndices, int nIndices);

    // 0xCAFCC0: end a batch (a thunk to Flush).
    void EndRender();

public:
    D3DPRIMITIVETYPE       m_ePrimitiveType;  // +0x04  current batch primitive type (1 / 4 / 5)
    DWORD                  m_nQueuedVertices; // +0x08  staged vertex count (low word = index base)
    DWORD                  m_nQueuedIndices;  // +0x0C  staged index count
    DWORD                  m_dwRenderMode;    // +0x10  render mode (written only)
    IDirect3DBaseTexture9* m_pTexture;        // +0x14  stage-0 texture for the batch
    const SEFRenderStates* m_pRenderStates;   // +0x18  one-shot render-state block (cleared on apply)
};

C_ASSERT(sizeof(CEFRenderSystem)                     == 0x1C);
C_ASSERT(offsetof(CEFRenderSystem, m_ePrimitiveType) == 0x04);
C_ASSERT(offsetof(CEFRenderSystem, m_nQueuedVertices)== 0x08);
C_ASSERT(offsetof(CEFRenderSystem, m_nQueuedIndices) == 0x0C);
C_ASSERT(offsetof(CEFRenderSystem, m_dwRenderMode)   == 0x10);
C_ASSERT(offsetof(CEFRenderSystem, m_pTexture)       == 0x14);
C_ASSERT(offsetof(CEFRenderSystem, m_pRenderStates)  == 0x18);

// The process-wide instance (0x1119EB4), constructed by the CRT static initializer and destroyed by
// an atexit stub.
extern CEFRenderSystem g_EFRenderSystem;
