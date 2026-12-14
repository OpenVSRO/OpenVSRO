#pragma once

#include <windows.h>
#include <stddef.h>

#include "CEFRenderSystem.h"   // SEFVertex

// CEFMesh (RTTI .?AVCEFMesh@@, vftable 0x00E0F664, 1 slot = scalar deleting destructor 0xCAF790).
// Polymorphic root, no base, sizeof 0x14. The shape of an effect element (the mesh cache of the EasyFx
// resources loads it from a .bms file, SEFResourceCaches::LoadMesh 0xCB1D50): the vertices in the effect
// vertex format and the triangle-list indices CEFElement::RenderMesh draws. Both buffers are plain heap
// blocks (operator new, released with free).
class CEFMesh
{
public:
    // 0xCAF680: no geometry.
    CEFMesh();
    // 0xCAF6A0: free both buffers (the scalar deleting destructor 0xCAF790 is compiler-generated).
    virtual ~CEFMesh();

    // 0xCAF7B0: a new (uninitialised) vertex buffer of nCount vertices in place of the old one.
    SEFVertex* AllocVertices(WORD nCount);
    // 0xCAF6D0: a new (uninitialised) index buffer of nCount indices in place of the old one.
    WORD* AllocIndices(WORD nCount);

public:
    SEFVertex*  m_pVertices;    // +0x04
    WORD        m_nVertices;    // +0x08
    WORD*       m_pIndices;     // +0x0C triangle list
    WORD        m_nIndices;     // +0x10
};

C_ASSERT(offsetof(CEFMesh, m_pVertices) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEFMesh, m_nVertices) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CEFMesh, m_pIndices) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CEFMesh, m_nIndices) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(sizeof(CEFMesh) == (sizeof(void*) == 8 ? 40 : 0x14));
