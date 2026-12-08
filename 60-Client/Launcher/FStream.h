#pragma once

#include <windows.h>
#include <stdio.h>

// Small stdio file wrapper (MathLib). The launcher reads and writes its configuration files
// through stack instances of it.
class CFStream
{
public:
    // 0x410430
    CFStream();
    // 0x410480 (the deleting destructor is 0x410460)
    virtual ~CFStream();                                                    // 0

    // 0x410490: closes the file and clears the state.
    void Close();
    // 0x4104e0: opens pszFileName for binary writing (bWrite) or reading. Reading an empty file
    // fails with a message box. 1 on success, 0 on failure.
    int Open(const char* pszFileName, int bWrite);
    // 0x4105f0: reads cb bytes; a read past the end of the file shows a message box instead.
    // Returns the fread result, or the message box result.
    size_t Read(void* pBuffer, size_t cb);
    // 0x410640: writes cb bytes; m_lSize follows the bytes written. Returns that count.
    size_t Write(const void* pData, size_t cb);

public:
    FILE*   m_pFile;            // +4
    char    m_szFileName[256];  // +8
    long    m_lStart;           // +108 position after opening
    long    m_lEnd;             // +10C file size (read mode)
    long    m_lSize;            // +110 m_lEnd - m_lStart
    size_t  m_nReadPos;         // +114 bytes read so far
    size_t  m_nWritePos;        // +118 bytes written so far
};

C_ASSERT(FIELD_OFFSET(CFStream, m_szFileName) == 8);
C_ASSERT(FIELD_OFFSET(CFStream, m_lStart) == 0x108);
C_ASSERT(FIELD_OFFSET(CFStream, m_nReadPos) == 0x114);
C_ASSERT(sizeof(CFStream) == 0x11C);
