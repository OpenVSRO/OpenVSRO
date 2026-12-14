#pragma once

#include <windows.h>
#include <d3d9.h>   // IDirect3DIndexBuffer9

// IIBStaticW (RTTI .?AVIIBStaticW@@, type descriptor 0xED8490, vftable 0xE0AB9C). Abstract index-buffer
// wrapper interface, no base. The vftable has six slots, all __purecall (0xB436FD) in the binary. Their
// roles are recovered from the concrete CIBStaticW owner (0xC1C400..0xC1C500): the six buffer operations
// below. The object is a bare vptr (sizeof 4). The constructor and destructor are non-virtual (no
// destructor slot in the table).
class IIBStaticW
{
public:
    // 0xBBDDB0: install the IIBStaticW vftable and return this (EAX = this).
    IIBStaticW();
    // 0xBBDDC0: reset the IIBStaticW vftable; no cleanup, no free. Non-virtual, EAX left untouched.
    ~IIBStaticW();

    // Slots 0..5: six pure virtual operations (every table entry is __purecall 0xB436FD). Roles recovered
    // from CIBStaticW's slot bodies.
    virtual IDirect3DIndexBuffer9* GetIndexBuffer() = 0;                     // slot 0 (owner 0xC1C480)
    virtual UINT GetCapacity() = 0;                                         // slot 1 (owner 0xC1C400)
    virtual BOOL IsLocked() = 0;                                            // slot 2 (owner 0xC1C410)
    virtual BOOL Lock(UINT nCount) = 0;                                     // slot 3 (owner 0xC1C490)
    virtual void Unlock() = 0;                                              // slot 4 (owner 0xC1C4E0)
    virtual void AppendLockedIndices(const void* pSrc, size_t nBytes) = 0;  // slot 5 (owner 0xC1C500)
};

C_ASSERT(sizeof(IIBStaticW) == (sizeof(void*) == 8 ? 8 : 4));
