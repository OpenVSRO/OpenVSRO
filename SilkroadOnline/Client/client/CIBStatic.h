#pragma once

#include <windows.h>
#include <stddef.h>
#include <string.h>              // memcpy, memset
#include <stdio.h>              // _snprintf
#include <d3d9.h>              // IDirect3DIndexBuffer9, D3DINDEXBUFFER_DESC, D3D constants
#include "IIndexBuffer.h"
#include "BSLib/BSDebug.h"     // BSAssertDialog
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device


// Assert source path baked into IndexBuffer.h (lines 320/356/359 drive the three BSAssertDialog sites).
static const char* const s_szIBFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\IndexBuffer.h";

// CIBStatic<T> (RTTI .?AV?$CIBStatic@G@@ for T=unsigned short; vftable 0xE0B268). A managed
// (D3DPOOL_MANAGED) Direct3D9 index buffer. The IIndexBuffer<T> base at +0x00 owns m_pIB plus the
// count/lock fields; this class adds the D3DINDEXBUFFER_DESC block and the locked-write cursor.
// sizeof 0x30 for T=WORD. Header-only template (only T=unsigned short is instantiated).
// Source objengine/IndexBuffer.h.
template<class T>
class CIBStatic : public IIndexBuffer<T>
{
public:
    CIBStatic();                                            // 0xBCBD50
    virtual ~CIBStatic();                                   // 0xBCBE50 (scalar deleting dtor 0xBCBEC0)
    virtual void Release();                                 // slot 3 (0xBCBD80)
    virtual BOOL Create(const UINT* pCount, int mode);      // slot 4 (0xBCE590)
    virtual T*   Lock(UINT nCount, DWORD* pOutErr);         // slot 5 (0xBCBDB0)
    virtual void Unlock();                                  // slot 6 (0xBCBE20)

    // 0xBC81D0 (non-virtual): copy nBytes into the locked cursor and advance it.
    void AppendLockedIndices(const void* pSrc, size_t nBytes);

public:
    D3DINDEXBUFFER_DESC m_desc;          // +0x14 (0x14 bytes): Format/Type/Usage/Pool/Size
    T*                  m_pLockedBuf;     // +0x28  locked write cursor (set by the wrapper, advanced here)
    int                 m_iLockedByte;    // +0x2C  remaining writable bytes
};

C_ASSERT(sizeof(CIBStatic<unsigned short>) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(CIBStatic<unsigned short>, m_desc)        == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CIBStatic<unsigned short>, m_pLockedBuf)  == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CIBStatic<unsigned short>, m_iLockedByte) == (sizeof(void*) == 8 ? 64 : 0x2C));

// 0xBCBD50
template<class T>
inline CIBStatic<T>::CIBStatic()
{
    // The IIndexBuffer<T> base ctor zeroes m_pIB/m_nCapacity/m_nUsed/m_bLocked; zero the desc and cursor.
    memset(&m_desc, 0, sizeof(m_desc));
    m_pLockedBuf = 0;
    m_iLockedByte = 0;
}

// 0xBCBE50
template<class T>
inline CIBStatic<T>::~CIBStatic()
{
    // quirk: the destructor releases m_pIB inline and does NOT route through Release() (slot 3). The
    // base dtor then restores the IIndexBuffer vptr and the member stays cleared.
    Unlock();
    if (this->m_pIB)
        this->m_pIB->Release();
    this->m_pIB = 0;
}

// slot 3 (0xBCBD80)
template<class T>
inline void CIBStatic<T>::Release()
{
    Unlock();                       // via the virtual slot in the original
    if (this->m_pIB)
    {
        this->m_pIB->Release();
        this->m_pIB = 0;
    }
    this->m_pIB = 0;                // quirk: redundant second store of m_pIB = 0
}

// slot 4 (0xBCE590)
template<class T>
inline BOOL CIBStatic<T>::Create(const UINT* pCount, int mode)
{
    this->m_nCapacity = *pCount;
    m_desc.Format = D3DFMT_INDEX16;              // 101
    m_desc.Size   = (UINT)(sizeof(T) * (*pCount));
    m_desc.Type   = D3DRTYPE_INDEXBUFFER;        // 7
    m_desc.Pool   = D3DPOOL_MANAGED;             // 1
    m_desc.Usage  = D3DUSAGE_WRITEONLY;          // 8
    if (mode == 1)
        m_desc.Usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;   // 0x18

    IDirect3DDevice9* pDevice = g_RStateMgr.m_pDevice;
    if (this->m_pIB)
    {
        this->m_pIB->Release();   // the buffer of a previous Create
        this->m_pIB = NULL;
    }
    HRESULT hr = pDevice->CreateIndexBuffer((UINT)(sizeof(T) * this->m_nCapacity), m_desc.Usage,
                                            D3DFMT_INDEX16, D3DPOOL_MANAGED, &this->m_pIB, NULL);
    if (hr != 0)
    {
        char detail[512];
        // debug-arg order from the pushes 0xBCE614..0xBCE631: capacity, used, locked, size, mode, usage,
        // format, lockedByte.
        _snprintf(detail, sizeof(detail), "\r\n-> (%d, %d, %d, %d, %d, %d, %d, %d)",
                  this->m_nCapacity, this->m_nUsed, this->m_bLocked, m_desc.Size, mode,
                  (int)m_desc.Usage, (int)m_desc.Format, m_iLockedByte);
        BSAssertDialog(320, s_szIBFile, "(IBStatic) Buffer Create Error. (%d)%s", (int)hr, detail);
        return FALSE;
    }
    return this->m_pIB != NULL;
}

// slot 5 (0xBCBDB0)
template<class T>
inline T* CIBStatic<T>::Lock(UINT nCount, DWORD* pOutErr)
{
    *pOutErr = 0;
    T* pData = 0;
    if (nCount > this->m_nCapacity)
        return 0;                       // quirk: silent null when over capacity
    if (!this->m_pIB)
        return 0;                       // quirk: silent null when uncreated
    // quirk: always locks from offset 0 regardless of the current used count.
    HRESULT hr = this->m_pIB->Lock(0, (UINT)(sizeof(T) * nCount), (void**)&pData, D3DLOCK_NOSYSLOCK);
    if (hr == D3D_OK)
    {
        this->m_bLocked = 1;
        *pOutErr = 0;                   // quirk: pOutErr is a dead out-param, always 0
        this->m_nUsed += nCount;        // quirk: Unlock never decrements m_nUsed
        return pData;
    }
    BSDebugOutput("Static Index Buffer Lock Error.");
    return 0;
}

// slot 6 (0xBCBE20)
template<class T>
inline void CIBStatic<T>::Unlock()
{
    if (this->m_bLocked && this->m_pIB)
    {
        this->m_pIB->Unlock();
        this->m_bLocked = 0;
    }
}

// 0xBC81D0
template<class T>
inline void CIBStatic<T>::AppendLockedIndices(const void* pSrc, size_t nBytes)
{
    if (!(m_pLockedBuf && this->m_bLocked))
        BSAssertDialog(356, s_szIBFile, "m_pLockedBuf && m_bLocked");
    m_iLockedByte -= (int)nBytes;
    if (m_iLockedByte < 0)
        BSAssertDialog(359, s_szIBFile, "m_iLockedByte >= 0");   // quirk: debug-break only, copy proceeds
    memcpy(m_pLockedBuf, pSrc, nBytes);
    // advance by sizeof(T)*(nBytes/sizeof(T)) bytes (the original's 2*(Size>>1) rounding for T=WORD).
    m_pLockedBuf = (T*)((char*)m_pLockedBuf + sizeof(T) * (nBytes / sizeof(T)));
}
