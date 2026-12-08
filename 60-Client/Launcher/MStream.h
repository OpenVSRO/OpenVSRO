#pragma once

#include <windows.h>

// Reader over a memory block (MathLib, the counterpart of CFStream). The launcher reads
// DIVISIONINFO.TXT through a stack instance of it. The block is not owned.
class CMStream
{
public:
    // 0x452680
    CMStream();
    // 0x4527b0 (deleting 0x4527c0): Clear.
    virtual ~CMStream();                                                    // 0

    // 0x4526a0: forgets the block; when one was set and not read to its end, a debug message
    // with its size and the bytes read goes to OutputDebugString.
    void Clear();
    // 0x452720: reads from pData (dwSize bytes) from now on. FALSE for a NULL block.
    BOOL SetBuffer(void* pData, DWORD dwSize);
    // 0x452760: copies cb bytes to pBuffer; a read past the end of the block shows a message box
    // instead.
    void Read(void* pBuffer, size_t cb);

public:
    BYTE*   m_pCur;         // +4   next byte to read
    DWORD   m_dw8;          // +8   set to 0, not used
    DWORD   m_dwSize;       // +C   block size (not used for the checks)
    DWORD   m_dwLimit;      // +10  block size the reads are checked against
    DWORD   m_dwRead;       // +14  bytes read so far
    DWORD   m_dw18;         // +18  set to 0, not used
};

C_ASSERT(FIELD_OFFSET(CMStream, m_pCur) == 4);
C_ASSERT(FIELD_OFFSET(CMStream, m_dwRead) == 0x14);
C_ASSERT(sizeof(CMStream) == 0x1C);
