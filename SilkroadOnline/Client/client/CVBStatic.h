#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                 // IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC
#include "IVertexBuffer.h"
#include "IVBStatic.h"

// CVBStatic (RTTI .?AVCVBStatic@@, vftable 0xE0C3AC). A managed (D3DPOOL_MANAGED), write-once-per-frame
// Direct3D9 vertex buffer. Two bases: IVertexBuffer at +0x00 (the five descriptor dwords) and IVBStatic
// at +0x18 (the buffer operations). sizeof 0x40. The IVertexBuffer fields carry the proven roles:
// m_field04 = capacity, m_field08 = write position, m_field0C = locked flag, m_field10 = stride,
// m_field14 = FVF. Source: objengine/VertexBuffer.cpp.
class CVBStatic : public IVertexBuffer, public IVBStatic
{
public:
    // 0xC02710.
    CVBStatic();
    // 0xC02760 (scalar deleting dtor 0xC02A70). Non-virtual body calls Release().
    virtual ~CVBStatic();

    // ---- IVertexBuffer overrides (primary vtable 0xE0C3AC) ----
    virtual void  Release();                                                      // slot 1 (0xC02590)
    // slot 2 (0xC02940): Create - fills the descriptor (base InitializeDescriptor) then creates the VB.
    virtual int   InitializeDescriptor(const int* pFvf, int nStride, const int* pCount, int bUseSW);
    virtual void* Lock(unsigned nCount, int* pOutStartVertex);                    // slot 3 (0xC023D0)
    virtual void  Unlock();                                                       // slot 4 (0xC02480)

    // ---- IVBStatic overrides (secondary vtable 0xE0C384) ----
    virtual int  GetVertexCapacity();                        // slot 1 (0xC02390)
    virtual int  GetVertexStride();                          // slot 2 (0xC023A0)
    virtual int  GetVertexFormat();                          // slot 3 (0xC023B0)
    virtual int  IsLocked();                                 // slot 4 (0xC023C0)
    virtual IDirect3DVertexBuffer9* GetVertexBuffer();       // slot 5 (0xC025D0)
    virtual int  BeginWrite(int nVertexCount);               // slot 6 (0xC024B0)
    virtual void EndWrite();                                 // slot 7 (0xC02500)
    virtual void Write(const void* pSrc, size_t nSize);      // slot 8 (0xC02520)

public:
    IDirect3DVertexBuffer9* m_pVB;         // +0x1C
    D3DVERTEXBUFFER_DESC    m_desc;        // +0x20 (0x18)
    void*                   m_pLockedBuf;  // +0x38  write cursor (BeginWrite)
    int                     m_iLockedByte; // +0x3C  remaining writable bytes
};

C_ASSERT(sizeof(CVBStatic) == (sizeof(void*) == 8 ? 88 : 0x40));
C_ASSERT(offsetof(CVBStatic, m_pVB) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CVBStatic, m_desc) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CVBStatic, m_pLockedBuf) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(offsetof(CVBStatic, m_iLockedByte) == (sizeof(void*) == 8 ? 80 : 0x3C));
