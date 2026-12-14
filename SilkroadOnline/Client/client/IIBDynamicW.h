#pragma once

#include <windows.h>
#include <d3d9.h>   // IDirect3DIndexBuffer9

// IIBDynamicW (RTTI .?AVIIBDynamicW@@). Abstract root interface, no base, primary vftable 0x00E0AB88
// with 4 __purecall slots. The object is a bare 4-byte vptr; no data fields proven. The constructor
// and destructor are non-virtual (they do not occupy vtable slots; both only (re)install the vptr).
// The slot roles are recovered from the concrete CIBDynamicW (vftable 0xE0C8B0).
class IIBDynamicW
{
public:
    // 0xBBDD90: install the vftable and return this.
    IIBDynamicW();
    // 0xBBDDA0: re-install the vftable (non-virtual destructor; no field cleanup, no free).
    ~IIBDynamicW();

    // Slots 0..3 are all __purecall in the original table (0x00E0AB88).
    virtual IDirect3DIndexBuffer9* GetIndexBuffer() = 0;                                   // slot 0 (owner 0xC1C460)
    virtual UINT GetCapacity() = 0;                                                       // slot 1 (owner 0xC1C3D0)
    virtual BOOL IsLocked() = 0;                                                          // slot 2 (owner 0xC1C3E0)
    // slot 3 (owner 0xC1C470): write nBytes of indices at the ring cursor; *pOutStartIndex = first index.
    virtual BOOL SetData(const void* pSrc, size_t nBytes, DWORD* pOutStartIndex) = 0;
};

C_ASSERT(sizeof(IIBDynamicW) == (sizeof(void*) == 8 ? 8 : 4));
