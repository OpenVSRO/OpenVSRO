#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                 // IDirect3DIndexBuffer9
#include "IIBDynamicW.h"
#include "CIBDynamic.h"

// CIBDynamicW (RTTI .?AVCIBDynamicW@@, vftable 0xE0C8B0, 4 slots). The dynamic twin of CIBStaticW: a
// wrapper over an embedded CIBDynamic<unsigned short> (+0x04, a member, not a base). Single base
// IIBDynamicW at +0x00; no own data fields. sizeof 0x30. Every slot forwards to the embedded buffer.
// The interface has no virtual destructor, so the wrapper is destroyed by direct call
// (CResourceMgr::DestroyDynamicIndexBuffer). Created by CResourceMgr::CreateDynamicIndexBuffer.
// Source objengine/IndexBuffer.h.
class CIBDynamicW : public IIBDynamicW
{
public:
    CIBDynamicW();                                                                  // 0xC1C880
    ~CIBDynamicW();                                                                 // 0xC1C8C0 (non-virtual)

    virtual IDirect3DIndexBuffer9* GetIndexBuffer();                                // slot 0 (0xC1C460)
    virtual UINT GetCapacity();                                                     // slot 1 (0xC1C3D0)
    virtual BOOL IsLocked();                                                        // slot 2 (0xC1C3E0)
    virtual BOOL SetData(const void* pSrc, size_t nBytes, DWORD* pOutStartIndex);   // slot 3 (0xC1C470)

    // 0xC1C3F0 (non-virtual): forward to the embedded buffer's Create (slot 4) - a tail-jump originally.
    BOOL InitializeBuffer(const UINT* pCount, int mode);

public:
    CIBDynamic<unsigned short> m_ib;   // +0x04  embedded index buffer (0x2C)
};

C_ASSERT(sizeof(CIBDynamicW) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(offsetof(CIBDynamicW, m_ib) == (sizeof(void*) == 8 ? 8 : 0x04));
