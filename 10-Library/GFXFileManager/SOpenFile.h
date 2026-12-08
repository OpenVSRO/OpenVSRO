#pragma once

#include <windows.h>

// SOpenFile.h: one open file of a pack container, the value of CPFileManager::m_openFiles (name
// ours; 50 bytes, unaligned fields). Inserted by NewFileId 0x1000AD2A (only nId set), filled by
// OpenFile 0x1000B30B (read: from the FM_FIND_DATA of the entry; write: from the new SPackObj;
// locked: from m_lockCache), used by Close / Read / Write / Seek / GetFileSize / GetFileTime /
// SetFileTime / GetFileName (CPFileManager.cpp).

#pragma pack(push, 1)
struct SOpenFile
{
    DWORD               nId;            // +00 the handle value (NewFileId); CloseAllFiles 0x10007921
    BYTE                bWrite;         // +04 opened with GENERIC_WRITE
    unsigned __int64    qwEntryPos;     // +05 position of the file's SPackObj
    unsigned __int64    qwDataPos;      // +0D position of the file data
    // +15: never written by OpenFile (0x1000B30B writes +0D..+14 and +16..); NewFileId copies an
    // uninitialised stack block over the value, so the byte is undefined. Nothing reads it.
    BYTE                byReserved15;   // +15
    DWORD               dwSize;         // +16 current size (write: grows with Write)
    unsigned __int64    qwCursor;       // +1A absolute file offset of the next read / write
    // Read: the size; write: the dwSize argument of Open (the space reserved by AllocateSpace;
    // Write 0x10007FCF clips to it when it is not 0).
    DWORD               dwCapacity;     // +22
    unsigned __int64    qwDirPos;       // +26 current directory block when the file was opened
    const char*         pszLockName;    // +2E locked mode: the m_lockCache key text of the file
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SOpenFile, bWrite) == 4);
C_ASSERT(FIELD_OFFSET(SOpenFile, qwEntryPos) == 5);
C_ASSERT(FIELD_OFFSET(SOpenFile, qwDataPos) == 13);
C_ASSERT(FIELD_OFFSET(SOpenFile, dwSize) == 22);
C_ASSERT(FIELD_OFFSET(SOpenFile, qwCursor) == 26);
C_ASSERT(FIELD_OFFSET(SOpenFile, dwCapacity) == 34);
C_ASSERT(FIELD_OFFSET(SOpenFile, qwDirPos) == 38);
C_ASSERT(FIELD_OFFSET(SOpenFile, pszLockName) == 46);
C_ASSERT(sizeof(SOpenFile) == 50);
