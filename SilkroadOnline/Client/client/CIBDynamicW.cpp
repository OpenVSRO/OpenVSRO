#include "CIBDynamicW.h"
#include "client/renderer/GfxBuffer.h"

// 0xC1C880
CIBDynamicW::CIBDynamicW()
{
    // The IIBDynamicW base ctor installs its vptr; the embedded CIBDynamic<unsigned short> member ctor
    // (inlined in the original) installs the buffer vptr, zeroes the counters / desc and sets
    // m_bDiscardNext. No own fields.
}

// 0xC1C8C0
CIBDynamicW::~CIBDynamicW()
{
    // Release the embedded buffer through its virtual slot 3; the member destructor (0xC1C6D0) and the
    // base ~IIBDynamicW then run automatically.
    m_ib.Release();
}

// slot 0 (0xC1C460)
GfxIndexBuffer* CIBDynamicW::GetIndexBuffer()
{
    return m_ib.m_pIB;
}

// slot 1 (0xC1C3D0)
UINT CIBDynamicW::GetCapacity()
{
    return m_ib.GetIndexCapacity();
}

// slot 2 (0xC1C3E0)
BOOL CIBDynamicW::IsLocked()
{
    return m_ib.IsLocked();
}

// slot 3 (0xC1C470)
BOOL CIBDynamicW::SetData(const void* pSrc, size_t nBytes, DWORD* pOutStartIndex)
{
    return m_ib.SetData(pSrc, nBytes, pOutStartIndex);   // tail-jump to 0xBEE090 on the member
}

// 0xC1C3F0
BOOL CIBDynamicW::InitializeBuffer(const UINT* pCount, int mode)
{
    return m_ib.Create(pCount, mode);
}
