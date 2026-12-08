#pragma once

#include <windows.h>
#include <stddef.h>
#include <string>            // std::string: the client std::allocator, the LOCKED pool (0x40F7B0 frees it)

class IFileManager;          // 10-Library/GFXFileManager/FileManager.h

// STextureLoadRequest (0x2C): a snapshot of a CTextureRuntime's pending load, taken under the
// runtime's critical section by CTextureRuntime::SnapshotLoadRequest (0xB88C60) and consumed by the
// loader worker (CTextureLoadingManager::ProcessTextureWorkBatch / OpenAndCreateRuntimeTexture). No
// RTTI; field names are ours. rtloading.cpp.
struct STextureLoadRequest
{
    IFileManager* pFileManager;   // +0x00
    DWORD         dwOffset;       // +0x04 position of the texture data inside the archive handle
    std::string   strPath;        // +0x08 texture file path (0x1C bytes); copied on the loader thread,
                                  //       so the locked allocator (an LString would use the unlocked pool)
    BYTE          bFlag;          // +0x24 cube / alt-create flag
    BYTE          pad[3];         // +0x25
    int           nLOD;           // +0x28 priority LOD
};

C_ASSERT(sizeof(STextureLoadRequest) == 0x2C);
C_ASSERT(offsetof(STextureLoadRequest, dwOffset) == 0x04);
C_ASSERT(offsetof(STextureLoadRequest, strPath)  == 0x08);
C_ASSERT(offsetof(STextureLoadRequest, bFlag)    == 0x24);
C_ASSERT(offsetof(STextureLoadRequest, nLOD)     == 0x28);
