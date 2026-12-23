#pragma once

#include <string>
#include <windows.h>
#include <stdio.h>

// FStream.h: CFStream, the small stdio file wrapper (MathLib) Replacer reads
// TempPath\Replace.pk with. Layout and bodies are the original's (the Replace.pk
// reader of the original Replacer.exe; the launcher's copy is the same class).
class CFStream
{
public:
    CFStream();
    virtual ~CFStream();                                                    // 0

    // Closes the file and clears the state.
    void Close();
    // Opens pszFileName for binary writing (nMode != 0) or reading (nMode == 0).
    // Reading an empty file fails with a message box. 1 on success, 0 on failure.
    int Open(const char* pszFileName, int nMode);
    // Reads cb bytes; a read past the end of the file shows a message box instead.
    void Read(void* pBuffer, size_t cb);
    // Writes cb bytes; m_lSize follows the bytes written.
    size_t Write(const void* pData, size_t cb);
    // Reads one length-prefixed string (int32 length, then length + 1 bytes
    // including the terminating zero). A non-positive length leaves the string.
    void ReadString(std::string& strString);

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
