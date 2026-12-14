#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                 // IDirect3DIndexBuffer9
#include "IIBStaticW.h"
#include "CIBStatic.h"

// CIBStaticW (RTTI .?AVCIBStaticW@@, vftable 0xE0C81C, 6 slots). Concrete wrapper over an embedded
// CIBStatic<unsigned short>. Single base IIBStaticW at +0x00; the index buffer is an EMBEDDED MEMBER at
// +0x04 (not a base). CIBStaticW has no own data fields. sizeof 0x34 = 4 + 0x30. Every vtable slot
// forwards to the embedded buffer (the original's this+4 adjustments). The base interface has no virtual
// destructor, so CIBStaticW has no deleting-dtor slot and is destroyed by direct call.
// Source objengine/IndexBuffer.h.
class CIBStaticW : public IIBStaticW
{
public:
    CIBStaticW();                                                       // 0xC1C510
    ~CIBStaticW();                                                      // 0xC1C550 (non-virtual)

    virtual IDirect3DIndexBuffer9* GetIndexBuffer();                    // slot 0 (0xC1C480)
    virtual UINT GetCapacity();                                        // slot 1 (0xC1C400)
    virtual BOOL IsLocked();                                           // slot 2 (0xC1C410)
    virtual BOOL Lock(UINT nCount);                                    // slot 3 (0xC1C490)
    virtual void Unlock();                                             // slot 4 (0xC1C4E0)
    virtual void AppendLockedIndices(const void* pSrc, size_t nBytes); // slot 5 (0xC1C500)

    // 0xC1C420 (non-virtual): forward to the embedded buffer's Create (slot 4) - a tail-jump originally.
    BOOL InitializeBuffer(const UINT* pCount, int mode);

public:
    CIBStatic<unsigned short> m_ib;   // +0x04  embedded index buffer (0x30)
};

C_ASSERT(sizeof(CIBStaticW) == (sizeof(void*) == 8 ? 80 : 0x34));
C_ASSERT(offsetof(CIBStaticW, m_ib) == (sizeof(void*) == 8 ? 8 : 0x04));
