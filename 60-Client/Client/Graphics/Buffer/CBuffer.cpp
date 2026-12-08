// dead in original (no construct site / 0 external xrefs) - ported for coverage
//
// Addresses mislabeled by classes.tsv as CBuffer and deliberately NOT ported here (other owners):
//   0x004ACE40  foreign setter at obj+0x1060 (owner unresolved)
//   0x004ACE50  CMsg/CMsgStreamBuffer flag write at obj+0x1054
//   0x004ACF60  CSockStream/CSession setter at obj+0x13C
//   0x004AD010  already-ported CClassLink<T>::Link

#include "CBuffer.h"

#include <string.h>   // memcpy, memmove
#include <stdlib.h>   // malloc, free  (operator new == malloc in this CRT)

// 0x004ACAA0
CBuffer::CBuffer()
{
    m_pBegin  = m_inline;
    m_pCapEnd = m_inline + 0x80;
    m_pRead   = m_inline;
    m_pWrite  = m_inline;
}

// 0x004ACAE0 (scalar deleting destructor 0x004ACAC0, vslot 0: runs this body, then frees `this`
// when the delete flag's bit0 is set - the compiler emits that thunk from this destructor).
CBuffer::~CBuffer()
{
    if (m_pBegin != m_inline)
        free(m_pBegin);   // only a heap block; the inline buffer is never freed
}

// 0x004ACB00
size_t CBuffer::EnsureWriteCapacity(size_t count)
{
    // quirk: the original returns whatever is left in eax (the writable size, or - on the grow
    // path - the new write pointer). No caller uses it; reproduced, not fixed.
    size_t result = (size_t)(m_pCapEnd - m_pWrite);
    if (count > result)
    {
        Compact();
        result = (size_t)m_pCapEnd;
        if (count > (size_t)(m_pCapEnd - m_pWrite))
        {
            size_t capacity = (size_t)(m_pCapEnd - m_pBegin);
            size_t need     = (size_t)(m_pWrite - m_pBegin) + count;
            // grow x1.5 until the used prefix plus `count` fits.
            // quirk: loops forever if capacity is 0 or 1 - unreachable, capacity is always >= 0x80.
            do
                capacity += capacity >> 1;
            while (capacity < need);

            BYTE* p = (BYTE*)malloc(capacity);   // original: operator new (== malloc here)
            if (!p)
                throw;   // original: _CxxThrowException(0, 0) - null rethrow; dead (malloc rarely 0)

            size_t readable = (size_t)(m_pWrite - m_pRead);
            memcpy(p, m_pRead, readable);        // copy only the unread bytes
            if (m_pBegin != m_inline)
                free(m_pBegin);                  // never free the inline buffer

            m_pBegin  = p;
            m_pCapEnd = p + capacity;
            m_pRead   = p;                       // read cursor rebased to the start
            m_pWrite  = p + readable;
            result = (size_t)m_pWrite;           // quirk: eax ends as the new write pointer
        }
    }
    return result;
}

// 0x004ACC20
void CBuffer::Compact()
{
    if (m_pBegin != m_pRead)
    {
        size_t readable = (size_t)(m_pWrite - m_pRead);
        memmove(m_pBegin, m_pRead, readable);    // original: overlap-safe memcpy variant
        m_pWrite -= (size_t)(m_pRead - m_pBegin);
        m_pRead = m_pBegin;
    }
}

// 0x004ACC50
void CBuffer::ShrinkToFit()
{
    // Only meaningful while on a heap block that is not already exactly full.
    if (m_pBegin == m_inline || m_pWrite == m_pCapEnd)
        return;

    size_t used    = (size_t)(m_pWrite - m_pBegin);   // includes any consumed prefix
    size_t readOff = (size_t)(m_pRead - m_pBegin);

    BYTE*  dst      = m_inline;
    size_t copySize = used;
    if (used > 0x80)
        dst = (BYTE*)malloc(used);                    // original: operator new (== malloc here)
    else
        copySize = 0x80;   // quirk: copies a fixed 0x80 bytes back into the inline buffer

    if (dst)
    {
        memcpy(dst, m_pBegin, copySize);
        if (m_pBegin != m_inline)
            free(m_pBegin);                           // never free the inline buffer

        m_pBegin  = dst;
        m_pCapEnd = dst + copySize;
        m_pRead   = dst + readOff;
        m_pWrite  = dst + used;
    }
}

// 0x004ACCD0
void CBuffer::CompactAndShrink()
{
    Compact();
    ShrinkToFit();
}

// 0x004ACBA0
void CBuffer::Reset()
{
    m_pRead  = m_pBegin;
    m_pWrite = m_pBegin;
}

// 0x004ACBF0
void CBuffer::Write(const void* src, size_t count)
{
    EnsureWriteCapacity(count);
    memcpy(m_pWrite, src, count);
    m_pWrite += count;
}

// 0x004ACBB0
BYTE* CBuffer::Read(void* dst, size_t count)
{
    size_t readable = (size_t)(m_pWrite - m_pRead);
    if (count > readable)
    {
        // quirk: on underflow the original copies `count` bytes (reading past m_pWrite) into
        // `dst`, then throws that same pointer as a `void*` exception. The copy happens ONLY on
        // this throw path - the normal path never touches `dst`. Reproduced verbatim; not fixed.
        memcpy(dst, m_pRead, count);
        throw (void*)dst;   // original: _CxxThrowException with 'void *' throw info, object = dst
    }
    m_pRead += count;
    return m_pRead;
}

// 0x004ACD80
size_t CBuffer::GetWriteOffset() const
{
    return (size_t)(m_pWrite - m_pBegin);
}

// 0x004ACD90
size_t CBuffer::GetReadOffset() const
{
    return (size_t)(m_pRead - m_pBegin);
}

// 0x004ACDB0
size_t CBuffer::GetReadableSize() const
{
    return (size_t)(m_pWrite - m_pRead);
}

// 0x004ACDC0
size_t CBuffer::GetWritableSize() const
{
    return (size_t)(m_pCapEnd - m_pWrite);
}

// 0x004ACDA0
BYTE* CBuffer::GetReadPtr() const
{
    return m_pRead;
}

// 0x004ACF10
BYTE* CBuffer::GetWritePtr() const
{
    return m_pWrite;
}
