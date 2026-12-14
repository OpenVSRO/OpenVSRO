#pragma once

// dead in original (no construct site / 0 external xrefs) - ported for coverage

#include <windows.h>
#include <stddef.h>

// CBuffer (RTTI .?AVCBuffer@@, vftable 0x00E1A388, one slot = the scalar deleting destructor;
// RTTI complete-object-locator 0x00E1A384 -> 0x00E36A20). A byte FIFO stream with a 128-byte
// inline small-buffer: four typed BYTE* cursors over either the inline storage or a heap block.
//
// TRUE sizeof is 0x94 (148). Derived from the ctor init layout only: the ctor at 0x004ACAA0 sets
// m_pCapEnd = this + 0x94 and the inline storage spans this+0x14..this+0x94 (0x80 bytes). The
// class is never instantiated in the shipped binary (the ctor has no callers and the vftable no
// xrefs beyond ctor/dtor), so the size is not cross-checked against an allocation site. The
// classes.tsv "405" figure is the sum of the method code bytes, not the object size.
//
// Storage invariant: m_pBegin == &m_inline[0] while inline; otherwise m_pBegin points at a
// heap block (operator new == malloc in this CRT) and the inline buffer is unused. The inline
// buffer is NEVER freed - every free is guarded by (m_pBegin != m_inline).
class CBuffer
{
public:
    // 0x004ACAA0: install the vftable, point all three cursors at the inline buffer and set the
    // capacity end to the inline buffer's end (begin = read = write = &m_inline, capEnd = +0x80).
    CBuffer();
    // 0x004ACAE0 (scalar deleting destructor 0x004ACAC0, vslot 0): reset the vftable and free the
    // storage only when it is a heap block (never the inline buffer).
    virtual ~CBuffer();

    // 0x004ACB00: make room for `count` more bytes at the write cursor. Compacts first; if still
    // short, grows capacity x1.5 into a fresh heap block, copies only the unread bytes, frees the
    // old heap block (not the inline buffer) and rebases the cursors (read cursor -> begin).
    void EnsureWriteCapacity(size_t count);

    // 0x004ACC20: slide the unread bytes down to m_pBegin so the consumed prefix is reclaimed.
    void Compact();

    // 0x004ACC50: release unused tail capacity - move the buffer contents into the inline buffer
    // (when they fit) or a tightly sized heap block, and free the old heap block.
    void ShrinkToFit();

    // 0x004ACCD0: Compact() then ShrinkToFit().
    void CompactAndShrink();

    // 0x004ACBA0: rewind both cursors to the start (read = write = begin); keeps the storage.
    void Reset();

    // 0x004ACBF0: ensure capacity for `count`, copy `count` bytes from `src` at the write cursor
    // and advance the write cursor.
    void Write(const void* src, size_t count);

    // 0x004ACBB0: advance the read cursor by `count` and return the new read cursor. On underflow
    // (count > readable) it instead copies `count` bytes to `dst` and throws - see the body for the
    // reproduced quirk. retn 4 => one stack arg (`dst`).
    BYTE* Read(void* dst, size_t count);

    // Inline accessors (no callers in the binary; ported for coverage).
    size_t GetWriteOffset()  const;   // 0x004ACD80: m_pWrite  - m_pBegin
    size_t GetReadOffset()   const;   // 0x004ACD90: m_pRead   - m_pBegin
    size_t GetReadableSize() const;   // 0x004ACDB0: m_pWrite  - m_pRead
    size_t GetWritableSize() const;   // 0x004ACDC0: m_pCapEnd - m_pWrite
    BYTE*  GetReadPtr()      const;   // 0x004ACDA0: m_pRead
    BYTE*  GetWritePtr()     const;   // 0x004ACF10: m_pWrite

public:
    BYTE* m_pBegin;          // +0x04  storage start (== m_inline when inline, else heap)
    BYTE* m_pCapEnd;         // +0x08  storage end (begin + capacity)
    BYTE* m_pRead;           // +0x0C  read cursor
    BYTE* m_pWrite;          // +0x10  write cursor
    BYTE  m_inline[0x80];    // +0x14  128-byte inline initial storage
};

C_ASSERT(sizeof(CBuffer) == (sizeof(void*) == 8 ? 168 : 0x94));
C_ASSERT(offsetof(CBuffer, m_pBegin) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CBuffer, m_pCapEnd) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CBuffer, m_pRead) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CBuffer, m_pWrite) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CBuffer, m_inline) == (sizeof(void*) == 8 ? 40 : 0x14));
