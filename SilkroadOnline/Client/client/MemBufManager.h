#pragma once

// MemBufManager.h: CMemBufManager (RTTI .?AVCMemBufManager@@; client vftable 0xD8AF40, launcher
// 0x49454C: the scalar deleting destructor only, 0x10 bytes), a bump allocator over 50 KB blocks
// that are only freed all at once. Shared by the game client and the launcher (the same class:
// both free 16-byte list nodes holding an SMemBufData); original path
// "D:\vss-od\Silkroad\Client\client\MemBufManager.cpp" (client assert texts). The launcher has one
// global instance and never allocates from it (its link keeps only the ctor, the destructor and
// Clear); the client allocates strings from an instance of a later layer (0x8CA8F0). Method names
// ours.

#include "BSLib/PoolStl.h"                  // LList
#include "client/MemBufData.h"

// CMemBufManager, size 0x10.
class CMemBufManager
{
public:
    enum { BUF_SIZE = 0xC800 };             // 51200, name from the assert text

    // client 0x56E610, launcher 0x43EF50
    CMemBufManager()
    {
    }
    // client 0x56EC40 (scalar deleting 0x56ECB0), launcher 0x43F0F0 (deleting 0x43F160): Clear.
    virtual ~CMemBufManager();                                              // 0

    // client 0x56EA90, launcher 0x43F080: frees every block (unchecked walk with the checked
    // iterator's end test), then empties the list.
    void Clear();
    // client 0x56EBE0: nSize bytes from the first block with room (a new block when none);
    // asserts (line 70) that the block did not overflow (a request above BUF_SIZE does).
    char* Alloc(int nSize);
    // client 0x56EC20: Alloc(nLen + 1) with a terminator at [nLen].
    char* AllocString(int nLen);

private:
    // client 0x56EB90: the first block where nSize more bytes fit, else NewBlock.
    SMemBufData* FindBlock(int nSize);
    // client 0x56EB00: appends an empty BUF_SIZE block and returns it (assert line 45).
    SMemBufData* NewBlock();

public:
    LList<SMemBufData>::Type    m_listData;     // +04
};

C_ASSERT(sizeof(CMemBufManager) == (sizeof(void*) == 8 ? 24 : 0x10));

#ifndef SRO_CLIENT
// Launcher 0x4b9004 (dynamic initialiser 0x490c90, destruction 0x491260).
extern CMemBufManager g_MemBufManager;
#endif
