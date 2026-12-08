#include "JArchiveMem.h"

#include <new>
#include <stdlib.h>

// 0x835890
CJArchiveMem::CJArchiveMem(size_t nSize)
{
    void* pBuffer = ::operator new(nSize);
    m_nSize = nSize;
    m_pBuffer = pBuffer;
    m_bOwnBuffer = true;
    m_nPosition = 0;
}

// 0x8368E0. The original allocates with operator new and releases with the CRT free.
CJArchiveMem::~CJArchiveMem()
{
    if (m_bOwnBuffer)
    {
        if (m_pBuffer)
            free(m_pBuffer);
        m_pBuffer = NULL;
        m_bOwnBuffer = false;
    }
}
