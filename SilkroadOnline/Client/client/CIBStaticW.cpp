#include "CIBStaticW.h"
#include "client/renderer/GfxBuffer.h"

// 0xC1C510
CIBStaticW::CIBStaticW()
{
    // The IIBStaticW base ctor installs its vptr; the embedded CIBStatic<unsigned short> member ctor
    // (inlined in the original) installs the buffer vptr and zeroes m_pIB..m_iLockedByte. No own fields.
}

// 0xC1C550
CIBStaticW::~CIBStaticW()
{
    // Release the embedded buffer through its virtual slot 3; the member subobject destructor (which
    // Unlocks and releases m_pIB again - already cleared) and the base ~IIBStaticW then run automatically.
    // Destruction is by direct call (the interface has no deleting-dtor slot).
    m_ib.Release();
}

// slot 0 (0xC1C480)
GfxIndexBuffer* CIBStaticW::GetIndexBuffer()
{
    return m_ib.m_pIB;
}

// slot 1 (0xC1C400)
UINT CIBStaticW::GetCapacity()
{
    return m_ib.GetIndexCapacity();
}

// slot 2 (0xC1C410)
BOOL CIBStaticW::IsLocked()
{
    return m_ib.IsLocked();
}

// slot 3 (0xC1C490)
BOOL CIBStaticW::Lock(UINT nCount)
{
    if (nCount == 0)
        nCount = m_ib.m_nCapacity;      // default: the whole buffer
    m_ib.m_nUsed = 0;                   // quirk: reset, though embedded Lock then does m_nUsed += nCount

    DWORD dwErr = 0;                    // the embedded Lock's dead out-param
    unsigned short* pLocked = m_ib.Lock(nCount, &dwErr);
    m_ib.m_pLockedBuf = pLocked;
    if (pLocked)
    {
        m_ib.m_iLockedByte = (int)(sizeof(unsigned short) * nCount);   // 2*count
        return TRUE;
    }
    return FALSE;
}

// slot 4 (0xC1C4E0)
void CIBStaticW::Unlock()
{
    m_ib.m_pLockedBuf = 0;
    m_ib.m_iLockedByte = 0;
    m_ib.Unlock();                      // embedded slot 6 (tail-jump originally)
}

// slot 5 (0xC1C500)
void CIBStaticW::AppendLockedIndices(const void* pSrc, size_t nBytes)
{
    m_ib.AppendLockedIndices(pSrc, nBytes);   // tail-jump to embedded 0xBC81D0
}

// 0xC1C420
BOOL CIBStaticW::InitializeBuffer(const UINT* pCount, int mode)
{
    return m_ib.Create(pCount, mode);   // tail-jump to embedded slot 4 (Create)
}
