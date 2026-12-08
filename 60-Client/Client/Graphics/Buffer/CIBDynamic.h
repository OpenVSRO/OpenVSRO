#pragma once

#include <windows.h>
#include <stddef.h>
#include <string.h>              // memset
#include <stdio.h>               // _snprintf
#include <d3d9.h>                // IDirect3DIndexBuffer9, D3DINDEXBUFFER_DESC, D3D constants
#include "IIndexBuffer.h"
#include "BSLib/BSDebug.h"       // BSAssertDialog, BSDebugOutput
#include "Client/Graphics/Shader/CRStateMgr.h"          // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device

// CIBDynamic<T> (RTTI .?AV?$CIBDynamic@G@@ for T=unsigned short; vftable 0xE0C838, 7 slots). The
// dynamic twin of CIBStatic<T>: a D3DPOOL_DEFAULT, D3DUSAGE_DYNAMIC index buffer written as a ring.
// Lock appends behind the used cursor with D3DLOCK_NOOVERWRITE and wraps to the start with
// D3DLOCK_DISCARD when the request would overflow (or after a Create, m_bDiscardNext). The
// IIndexBuffer<T> base at +0x00 owns m_pIB and the counters; m_nUsed is the ring cursor. Slots 0/1
// stay the base's GetIndexCapacity / IsLocked. sizeof 0x2C for T=WORD. Header-only template (only
// T=unsigned short is instantiated): owned by CIBDynamicW and directly by CObjRenderer (+0x0C).
// Source objengine/IndexBuffer.h.
template<class T>
class CIBDynamic : public IIndexBuffer<T>
{
public:
    CIBDynamic();                                           // 0xC1C5D0 (inlined at every use)
    virtual ~CIBDynamic();                                  // 0xC1C6D0 (scalar deleting dtor 0xC1C860)
    virtual void Release();                                 // slot 3 (0xC1C430)
    virtual BOOL Create(const UINT* pCount, int mode);      // slot 4 (0xC1C740)
    // slot 5 (0xC1C600): lock nCount indices behind the ring cursor; *pOutStartIndex = first index.
    virtual T*   Lock(UINT nCount, DWORD* pOutStartIndex);
    virtual void Unlock();                                  // slot 6 (0xC1C6A0)

public:
    D3DINDEXBUFFER_DESC m_desc;          // +0x14 (0x14 bytes): Format/Type/Usage/Pool/Size
    BOOL                m_bDiscardNext;  // +0x28  the next Lock wraps with DISCARD (1 after ctor / Create)
};

C_ASSERT(sizeof(CIBDynamic<unsigned short>) == 0x2C);
C_ASSERT(offsetof(CIBDynamic<unsigned short>, m_desc)         == 0x14);
C_ASSERT(offsetof(CIBDynamic<unsigned short>, m_bDiscardNext) == 0x28);

// 0xC1C5D0
template<class T>
inline CIBDynamic<T>::CIBDynamic()
{
    // The IIndexBuffer<T> base ctor zeroes m_pIB/m_nCapacity/m_nUsed/m_bLocked.
    memset(&m_desc, 0, sizeof(m_desc));
    m_bDiscardNext = TRUE;
}

// 0xC1C6D0
template<class T>
inline CIBDynamic<T>::~CIBDynamic()
{
    // Like CIBStatic: unlock, release m_pIB inline (not through slot 3); m_pIB is cleared afterwards.
    Unlock();
    if (this->m_pIB)
        this->m_pIB->Release();
    this->m_pIB = 0;
}

// slot 3 (0xC1C430)
template<class T>
inline void CIBDynamic<T>::Release()
{
    Unlock();                       // through the virtual slot in the original
    if (this->m_pIB)
    {
        this->m_pIB->Release();
        this->m_pIB = 0;
    }
    this->m_pIB = 0;                // quirk: redundant second store (as CIBStatic)
}

// slot 4 (0xC1C740)
template<class T>
inline BOOL CIBDynamic<T>::Create(const UINT* pCount, int mode)
{
    this->m_nCapacity = *pCount;
    m_desc.Format = D3DFMT_INDEX16;                              // 101
    m_desc.Size   = (UINT)(sizeof(T) * (*pCount));
    m_desc.Type   = D3DRTYPE_INDEXBUFFER;                        // 7
    m_desc.Pool   = D3DPOOL_DEFAULT;                             // 0
    m_desc.Usage  = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC;       // 0x208
    if (mode == 1)
        m_desc.Usage |= D3DUSAGE_SOFTWAREPROCESSING;             // 0x218

    HRESULT hr = g_RStateMgr.m_pDevice->CreateIndexBuffer((UINT)(sizeof(T) * this->m_nCapacity),
                                                         m_desc.Usage, D3DFMT_INDEX16, D3DPOOL_DEFAULT,
                                                         &this->m_pIB, NULL);
    if (this->m_pIB)
    {
        D3DINDEXBUFFER_DESC desc;   // quirk: the buffer's description is read and thrown away
        this->m_pIB->GetDesc(&desc);
    }
    if (hr != 0)
    {
        char detail[512];
        _snprintf(detail, sizeof(detail), "\r\n-> (%d, %d, %d, %d, %d, %d, %d, %d)",
                  this->m_nCapacity, this->m_nUsed, this->m_bLocked, m_desc.Size, mode,
                  (int)m_desc.Usage, (int)m_desc.Format, m_bDiscardNext);
        BSAssertDialog(145, "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\IndexBuffer.h",
                       "(IBDynamic) Buffer Create Error. (%d)%s", (int)hr, detail);
        return FALSE;
    }
    return this->m_pIB != NULL;
}

// slot 5 (0xC1C600)
template<class T>
inline T* CIBDynamic<T>::Lock(UINT nCount, DWORD* pOutStartIndex)
{
    *pOutStartIndex = 0;
    T* pData = 0;
    if (nCount > this->m_nCapacity)
        return 0;
    if (!this->m_pIB)
        return 0;

    DWORD dwFlags = D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK;               // 0x1800: append
    if (m_bDiscardNext || nCount + this->m_nUsed > this->m_nCapacity)
    {
        m_bDiscardNext = FALSE;
        this->m_nUsed = 0;
        dwFlags = D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;                     // 0x2800: wrap
    }
    HRESULT hr = this->m_pIB->Lock((UINT)(sizeof(T) * this->m_nUsed), (UINT)(sizeof(T) * nCount),
                                   (void**)&pData, dwFlags);
    if (hr == D3D_OK)
    {
        this->m_bLocked = 1;
        *pOutStartIndex = this->m_nUsed;
        this->m_nUsed += nCount;
        return pData;
    }
    BSDebugOutput("Dynamic Index Buffer Lock Error (%d,%d, %d, %x)", this->m_nUsed, (int)sizeof(T),
                  nCount, pData);
    return 0;
}

// slot 6 (0xC1C6A0)
template<class T>
inline void CIBDynamic<T>::Unlock()
{
    if (this->m_bLocked && this->m_pIB)
    {
        this->m_pIB->Unlock();
        this->m_bLocked = 0;
    }
}
