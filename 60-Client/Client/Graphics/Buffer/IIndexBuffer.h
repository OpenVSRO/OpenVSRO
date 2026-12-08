#pragma once

#include <windows.h>
#include <stddef.h>
#include <string.h>               // memcpy
#include <d3d9.h>                 // IDirect3DIndexBuffer9
#include "BSLib/BSDebug.h"        // BSAssertDialog

// IIndexBuffer<T> (RTTI .?AU?$IIndexBuffer@G@@ for T=unsigned short; struct; vftable 0xE0B1E0). The
// index-buffer interface, no base. Unlike the vertex side (where the D3D pointer is a derived member),
// the index base OWNS the IDirect3DIndexBuffer9 pointer. Seven vtable slots: 0 GetIndexCapacity and
// 1 IsLocked are implemented in the base, 2 is the virtual destructor, 3 Release is a nullsub the
// concrete CIBStatic overrides, and 4..6 (Create/Lock/Unlock) are pure. sizeof for T=WORD is 0x14.
// Header-only template: the binary only instantiates T=unsigned short. Source objengine/IndexBuffer.h.
template<class T>
struct IIndexBuffer
{
    // 0xBC8C20 (always inlined): install the vftable and zero m_pIB/m_nCapacity/m_nUsed/m_bLocked.
    IIndexBuffer() : m_pIB(0), m_nCapacity(0), m_nUsed(0), m_bLocked(0) {}

    // slot 0 (0xBC8C40): the index capacity. Base-implemented; reused by CIBStatic and CIBStaticW.
    virtual UINT GetIndexCapacity() { return m_nCapacity; }
    // slot 1 (0xBC8C50): the locked flag. Base-implemented.
    virtual BOOL IsLocked()         { return m_bLocked; }
    // slot 2 (0xBCBD20 scalar deleting dtor; ordinary body 0xBCB8F0): restore the interface vptr only;
    // no field cleanup, no free.
    virtual ~IIndexBuffer() {}
    // slot 3 (0xBC8160 nullsub in the base): release the GPU resource. CIBStatic overrides it (0xBCBD80).
    virtual void Release() {}
    // slot 4: create the index buffer for a given index count and creation mode.
    virtual BOOL Create(const UINT* pCount, int mode) = 0;
    // slot 5: lock nCount indices for writing; returns the mapped pointer. pOutErr is a dead out-param.
    virtual T*   Lock(UINT nCount, DWORD* pOutErr) = 0;
    // slot 6: unlock the buffer.
    virtual void Unlock() = 0;

    // 0xBEE090 (non-virtual; IndexBuffer.h line 153): lock nBytes / sizeof(T) indices through slot 5,
    // copy pSrc in and unlock through slot 6. pOutStartIndex receives what the concrete Lock reports
    // (the dynamic buffer's first index). A fault in the copy is caught (SEH), unlocks and fails.
    // Used by CIBDynamicW slot 3 and by the CObjRendererVS mesh passes on CObjRenderer's dynamic buffer.
    BOOL SetData(const void* pSrc, size_t nBytes, DWORD* pOutStartIndex);

public:
    IDirect3DIndexBuffer9* m_pIB;        // +0x04  the D3D index buffer (a BASE member on the index side)
    UINT                   m_nCapacity;  // +0x08  index capacity
    UINT                   m_nUsed;      // +0x0C  running used index count
    BOOL                   m_bLocked;    // +0x10  locked flag
};

C_ASSERT(sizeof(IIndexBuffer<unsigned short>) == 0x14);
C_ASSERT(offsetof(IIndexBuffer<unsigned short>, m_pIB)       == 0x04);
C_ASSERT(offsetof(IIndexBuffer<unsigned short>, m_nCapacity) == 0x08);
C_ASSERT(offsetof(IIndexBuffer<unsigned short>, m_nUsed)     == 0x0C);
C_ASSERT(offsetof(IIndexBuffer<unsigned short>, m_bLocked)   == 0x10);

// 0xBEE090
template<class T>
inline BOOL IIndexBuffer<T>::SetData(const void* pSrc, size_t nBytes, DWORD* pOutStartIndex)
{
    if (nBytes % sizeof(T) != 0)
        BSAssertDialog(153, "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\Indexbuffer.h",
                       "(iSrcByte % sizeof(IndexType)) == 0");
    T* pLocked = Lock((UINT)(nBytes / sizeof(T)), pOutStartIndex);
    if (!pLocked)
        return FALSE;
    __try
    {
        memcpy(pLocked, pSrc, nBytes);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Unlock();
        return FALSE;
    }
    Unlock();
    return TRUE;
}
