#pragma once

#include <windows.h>
#include <stddef.h>

// CDDJMem (RTTI .?AVCDDJMem@@, vftable 0xE088A0, 1 slot = scalar deleting destructor). Leaf, no base.
// A 16-byte memory-block descriptor used as a stack temporary by the CDDJFile texture load/save paths.
// It either OWNS a heap block (allocated by AllocateBuffer, freed on destroy) or BORROWS a caller
// buffer (the process-wide texture scratch buffer). There is no grow/realloc: AllocateBuffer frees any
// owned block and allocates a fresh exact-size one.
class CDDJMem
{
public:
    // 0xB8BD30: default (owning) descriptor, empty.
    CDDJMem();
    // 0xB8BD50: borrow a caller buffer. Guards lnSize <= lnTempSize (MessageBox + int3 on violation).
    CDDJMem(BYTE* pTempBuffer, LONG lnTempSize, LONG lnSize);
    // slot 0: 0xB8C090 scalar deleting destructor, generated from the non-deleting body 0xB8C060:
    // frees the block only when owned, then zeroes the pointer and size.
    virtual ~CDDJMem();

    // 0xB8BDD0: valid byte count.
    LONG  GetSize() const;
    // 0xB8BDE0: block pointer.
    BYTE* GetBuffer() const;
    // 0xB8BDF0: whether this descriptor owns (and will free) its block.
    BOOL  OwnsBuffer() const;

    // 0xB8DC20: release any owned block, then allocate a fresh owned block of exactly `size` bytes.
    // Returns the new buffer (NULL on allocation failure, which leaves size 0 and owns still set).
    BYTE* AllocateBuffer(size_t size);

public:
    LONG  m_size;        // +0x04 valid byte count (0 when empty)
    BOOL  m_ownsBuffer;  // +0x08 1 = owns heap block (freed on destroy), 0 = borrowed
    BYTE* m_pBuffer;     // +0x0C block pointer
};

C_ASSERT(offsetof(CDDJMem, m_size) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CDDJMem, m_ownsBuffer) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(CDDJMem, m_pBuffer) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(CDDJMem) == (sizeof(void*) == 8 ? 24 : 0x10));
