#pragma once

#include <d3d9.h>   // IDirect3DVertexBuffer9

// IVBDynamic (RTTI .?AVIVBDynamic@@, vtable 0xE0C1F4, 7 slots). The secondary interface of CVBDynamic
// (a D3DPOOL_DEFAULT ring-buffered vertex buffer). No data members (sizeof 4, vptr only). Unlike
// IVBStatic's BeginWrite/EndWrite/Write, it exposes a single UploadVertices operation.
class IVBDynamic
{
public:
    IVBDynamic() {}                                            // 0xC020F0 (vptr only)
    virtual ~IVBDynamic() {}                                   // slot 0
    virtual int  GetVertexCapacity() = 0;                      // slot 1
    virtual int  GetVertexStride() = 0;                        // slot 2
    virtual int  GetVertexFormat() = 0;                        // slot 3 (FVF)
    virtual int  IsLocked() = 0;                               // slot 4
    virtual IDirect3DVertexBuffer9* GetVertexBuffer() = 0;     // slot 5
    virtual int  UploadVertices(const void* pSrc, int nSrcBytes, int* pOutStartVertex) = 0;  // slot 6
};

C_ASSERT(sizeof(IVBDynamic) == 4);
