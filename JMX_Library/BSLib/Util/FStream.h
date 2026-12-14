#pragma once

#include <windows.h>
#include <stdio.h>

// CFStream (vftable CFStream::vftable, MathLib): the read-only stdio file of the game server
// (FStream.cpp); the launcher's copy (Client\Launcher\FStream.h) has the same layout and can
// also write.
class CFStream
{
public:
    // sub_976200 (stream in eax)
    CFStream();
    // sub_976250: Close.
    virtual ~CFStream();

    // sub_976260 (stream in eax): the file closed, the name and the positions cleared.
    void Close();
    // sub_9762B0 (name in ebx, stream in esi): opens the file for binary reading; an empty
    // file shows a message box and fails. 1 on success, 0 on failure.
    int Open(const char* pszFileName);
    // sub_9763C0 (size in edi, stream in esi; buffer pushed): reads cb bytes; a read past the
    // end shows a message box instead. Returns the fread result or the message box result.
    size_t Read(void* pBuffer, size_t cb);
    // 0x976390 (_fseek_wrap): seeks to the offset from the start position; -1 without a file,
    // else 1 when fseek succeeded.
    int Seek(long lOffset);

public:
    FILE*   m_pFile;            // +4
    char    m_szFileName[256];  // +8
    long    m_lStart;           // +108 position after opening
    long    m_lEnd;             // +10C file size
    long    m_lSize;            // +110 m_lEnd - m_lStart
    size_t  m_nReadPos;         // +114 bytes read so far
    size_t  m_nWritePos;        // +118
};

C_ASSERT(FIELD_OFFSET(CFStream, m_lSize) == (sizeof(void*) == 8 ? 280 : 0x110));
C_ASSERT(sizeof(CFStream) == (sizeof(void*) == 8 ? 304 : 0x11C));
