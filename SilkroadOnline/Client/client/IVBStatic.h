#pragma once

#include <d3d9.h>   // IDirect3DVertexBuffer9

// IVBStatic (RTTI .?AVIVBStatic@@, vtable 0xE0C324, 9 slots). The secondary interface of CVBStatic
// (a managed, write-once-per-frame vertex buffer). No data members (sizeof 4, vptr only). Slot 0 is
// the (virtual) destructor; slots 1..8 are the buffer operations the concrete class implements.
class IVBStatic
{
public:
    IVBStatic() {}                                             // 0xC025C0 (vptr only)
    virtual ~IVBStatic() {}                                    // slot 0
    virtual int  GetVertexCapacity() = 0;                      // slot 1
    virtual int  GetVertexStride() = 0;                        // slot 2
    virtual int  GetVertexFormat() = 0;                        // slot 3 (FVF)
    virtual int  IsLocked() = 0;                               // slot 4
    virtual IDirect3DVertexBuffer9* GetVertexBuffer() = 0;     // slot 5
    virtual int  BeginWrite(int nVertexCount) = 0;             // slot 6
    virtual void EndWrite() = 0;                               // slot 7
    virtual void Write(const void* pSrc, size_t nSize) = 0;    // slot 8
};

C_ASSERT(sizeof(IVBStatic) == (sizeof(void*) == 8 ? 8 : 4));
