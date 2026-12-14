#pragma once

#include <windows.h>
#include <stddef.h>
#include "CTextureRuntime.h"   // base (sizeof 0x54) + LString
#include "BSLib/PoolStl.h"     // LString

// CFTPRuntimeTexture (RTTI .?AVCFTPRuntimeTexture@@ : CTextureRuntime, vftable 0xD82EBC). A runtime
// texture that falls back to an FTP download when the local resource is missing (built by the
// factory at 0x501120). It adds a name string and a parameter tag; it overrides only the base's
// scalar-deleting destructor (slot 0) and inherits ReplaceTexture (slot 1) and GetTexture (slot 2).
class CFTPRuntimeTexture : public CTextureRuntime
{
public:
    // 0x4FC010.
    CFTPRuntimeTexture();
    // 0x4FC040 (body) / 0x4FC2C0 (scalar-deleting thunk, slot 0).
    virtual ~CFTPRuntimeTexture();

    // 0x4FA180 / 0x4FA190 (inline interlocked +0x54): one more reference / one less (the new count).
    LONG AddRef()    { return InterlockedIncrement(&m_lRefCount); }
    LONG ReleaseRef() { return InterlockedDecrement(&m_lRefCount); }

    LONG    m_lRefCount; // +0x54 interlocked reference count (RequestRemoteTexture gives it the first)
    LString m_strName;   // +0x58 source name (copied from the factory argument)
    DWORD   m_dwParam;   // +0x74 factory tag
    DWORD   m_dwTimeoutMs; // +0x78 ms left before the download is requested again (UpdateAsyncObjects 0x4FFB50)
};

C_ASSERT(sizeof(CFTPRuntimeTexture) == (sizeof(void*) == 8 ? 176 : 0x7C));
C_ASSERT(offsetof(CFTPRuntimeTexture, m_strName) == (sizeof(void*) == 8 ? 136 : 0x58));
C_ASSERT(offsetof(CFTPRuntimeTexture, m_dwParam) == (sizeof(void*) == 8 ? 168 : 0x74));
C_ASSERT(offsetof(CFTPRuntimeTexture, m_dwTimeoutMs) == (sizeof(void*) == 8 ? 172 : 0x78));
