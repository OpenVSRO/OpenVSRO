#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>                 // IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC
#include "IVertexBuffer.h"
#include "IVBDynamic.h"

// CVBDynamic (RTTI .?AVCVBDynamic@@, vftable 0xE0C36C). The twin of CVBStatic for dynamic
// (D3DPOOL_DEFAULT, D3DUSAGE_DYNAMIC) vertex buffers: it ring-buffers writes, locking with NOOVERWRITE
// until the cursor would overflow, then DISCARD to wrap. Two bases: IVertexBuffer at +0x00 and
// IVBDynamic at +0x18. sizeof 0x40. Source: objengine/VertexBuffer.cpp.
class CVBDynamic : public IVertexBuffer, public IVBDynamic
{
public:
    // 0xC02650.
    CVBDynamic();
    // 0xC026A0 (scalar deleting dtor 0xC027F0). Non-virtual body calls Release().
    virtual ~CVBDynamic();

    // ---- IVertexBuffer overrides (primary vtable 0xE0C36C) ----
    virtual void  Release();                                                      // slot 1 (0xC02360)
    // slot 2 (0xC02810): Create - fill the descriptor (base InitializeDescriptor) then create the VB.
    virtual int   InitializeDescriptor(const int* pFvf, int nStride, const int* pCount, int bUseSW);
    virtual void* Lock(unsigned nCount, int* pOutStartVertex);                    // slot 3 (0xC02260)
    virtual void  Unlock();                                                       // slot 4 (0xC02330)

    // ---- IVBDynamic overrides (secondary vtable 0xE0C34C) ----
    virtual int  GetVertexCapacity();                        // slot 1 (0xC02130)
    virtual int  GetVertexStride();                          // slot 2 (0xC02140)
    virtual int  GetVertexFormat();                          // slot 3 (0xC02150)
    virtual int  IsLocked();                                 // slot 4 (0xC02160)
    virtual IDirect3DVertexBuffer9* GetVertexBuffer();       // slot 5 (0xC02110)
    virtual int  UploadVertices(const void* pSrc, int nSrcBytes, int* pOutStartVertex);  // slot 6 (0xC02170)

    // 0xC02120: the locked byte count (no callers; m_iLockedByte is never written after the ctor).
    int GetLockedByteCount() const;

public:
    IDirect3DVertexBuffer9* m_pVB;          // +0x1C
    D3DVERTEXBUFFER_DESC    m_desc;         // +0x20 (0x18)
    int                     m_bDiscardNext; // +0x38  forces the next Lock to DISCARD (init 1)
    int                     m_iLockedByte;  // +0x3C  (init 0; only ever read)
};

C_ASSERT(sizeof(CVBDynamic) == 0x40);
C_ASSERT(offsetof(CVBDynamic, m_pVB) == 0x1C);
C_ASSERT(offsetof(CVBDynamic, m_desc) == 0x20);
C_ASSERT(offsetof(CVBDynamic, m_bDiscardNext) == 0x38);
C_ASSERT(offsetof(CVBDynamic, m_iLockedByte) == 0x3C);

// The static dynamic-VB instance (0x1119F58).
extern CVBDynamic g_DynamicVB;
