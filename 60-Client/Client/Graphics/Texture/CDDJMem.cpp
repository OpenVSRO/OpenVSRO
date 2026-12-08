#include "CDDJMem.h"
#include <stdlib.h>   // free
#include <new>        // operator new


// 0xB8BD30 — default owning descriptor, empty.
CDDJMem::CDDJMem()
{
    m_size = 0;
    m_pBuffer = 0;
    m_ownsBuffer = 1;
}

// 0xB8BD50 — borrow a caller-provided buffer.
CDDJMem::CDDJMem(BYTE* pTempBuffer, LONG lnTempSize, LONG lnSize)
{
    if (lnSize > lnTempSize)
    {
        // quirk: the diagnostic ends in a debug break but does not abort; it falls through.
        MessageBoxA(0, "CDDJMem(BYTE *pTempBuffer,LONG lnTempSize,LONG lnSize)", "", 0);   // caption: the empty string 0xE16204
        __debugbreak();
    }
    m_size = lnSize;
    m_pBuffer = pTempBuffer;
    m_ownsBuffer = 0;
}

// 0xB8C060 (body of the slot-0 scalar deleting dtor 0xB8C090) — free only when owned, then clear the
// pointer and size (m_ownsBuffer is intentionally left unchanged, as in the original).
CDDJMem::~CDDJMem()
{
    if (m_ownsBuffer && m_pBuffer)
        free(m_pBuffer);   // paired with the operator new in AllocateBuffer (VC2005 new == malloc)
    m_pBuffer = 0;
    m_size = 0;
}

// 0xB8BDD0
LONG CDDJMem::GetSize() const
{
    return m_size;
}

// 0xB8BDE0
BYTE* CDDJMem::GetBuffer() const
{
    return m_pBuffer;
}

// 0xB8BDF0
BOOL CDDJMem::OwnsBuffer() const
{
    return m_ownsBuffer;
}

// 0xB8DC20 — release any owned block and allocate a fresh owned block of exactly `size` bytes.
BYTE* CDDJMem::AllocateBuffer(size_t size)
{
    if (m_ownsBuffer && m_pBuffer)
        free(m_pBuffer);
    m_pBuffer = 0;
    m_size = 0;
    m_ownsBuffer = 1;
    m_pBuffer = (BYTE*)::operator new(size);
    if (m_pBuffer)
        m_size = (LONG)size;   // quirk: on allocation failure owns stays 1, buffer NULL, size 0
    return m_pBuffer;
}
