#pragma once

// MemBufData.h: SMemBufData, one block of CMemBufManager (MemBufManager.h): the buffer and how
// much of it is used. Member names from the client's assert texts ("( d.nCurSize == 0) &&
// ( d.pBuffer == data.pBuffer)", "data.nCurSize <= BUF_SIZE"); the struct name is ours.

// SMemBufData (POD), size 8.
struct SMemBufData
{
    void*   pBuffer;    // +00 BUF_SIZE (0xC800) bytes from operator new
    int     nCurSize;   // +04 bytes handed out
};
