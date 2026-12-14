#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>            // IDirect3DTexture9
#include "BSLib/PoolStl.h"   // LString
#include "STextureLoadRequest.h"

class IFileManager;          // JMX_Library/GFXFileManager/FileManager.h

// ETextureState (CTextureRuntime::m_nState). rtloading.cpp.
enum ETextureState
{
    TEX_EMPTY   = 0,   // no texture, nothing queued
    TEX_LOADING = 1,   // a load has been queued on the worker thread
    TEX_READY   = 2    // a texture is bound and ready
};

// CTextureRuntime (RTTI .?AVCTextureRuntime@@, vftable 0xE08864, 3 slots, no base). rtloading.cpp.
// An async/sync device-texture holder registered with the texture loading manager singleton
// (g_pRTTextureLoadingManager). The loader worker thread publishes into m_pLoadedTexture; the
// consumer side lazily promotes it into m_pTexture. m_pLoadedTexture and m_pTexture alias the same
// single reference (no AddRef on promotion); disposal is deferred to the worker thread.
//
// Base of CFTPRuntimeTexture and an embedded member of CPrimTexture.
class CTextureRuntime
{
public:
    // 0xB8B080: zero the fields, init m_cs, register with the manager singleton.
    CTextureRuntime();
    // 0xB8B300 (body) / 0xB8B5B0 (scalar-deleting thunk, slot 0): unregister, ResetTexture, free the
    // path string. Quirk: never DeleteCriticalSection(m_cs).
    virtual ~CTextureRuntime();                                       // slot 0

    // 0xB87EB0 (slot 1): take ownership of pTex (no AddRef), release the old one, mark ready, SetLOD.
    virtual void ReplaceTexture(IDirect3DTexture9* pTex, int nLOD);   // slot 1
    // 0xB875C0 (slot 2): lazily promote m_pLoadedTexture into m_pTexture and return it (no AddRef).
    virtual IDirect3DTexture9* GetTexture();                          // slot 2

    // 0xB875E0 / 0xB87610: interlocked state reads.
    BOOL IsLoaded();
    BOOL IsLoading();

    // 0xB87510 / 0xB87560: priority LOD, re-applied to the bound texture when it changes.
    void SetLOD(int nLOD);
    int  GetLOD();

    // 0xB87580: loader-thread publish of a freshly created texture.
    void SetLoadedTexture(IDirect3DTexture9* pTex);

    // 0xB8B140: queue an async load of a packed texture (archive fm index, path, offset, flag).
    void RequestLoad(int nFMType, const char* pszPath, DWORD dwOffset, BOOL bFlag);
    // 0xB8B200: convenience overload (loose path, offset 0).
    void RequestLoad(int nFMType, const LString& path, BOOL bFlag);

    // 0xB8B100: queue the current texture for disposal and reset to empty.
    void ResetTexture();

    // 0xB88C60: copy the pending load parameters out under m_cs (for the worker).
    void SnapshotLoadRequest(STextureLoadRequest* pOut);

    // 0xB88A90: load now from an already-open archive handle (synchronous).
    int LoadFromStreamSync(IFileManager* pFM, HANDLE hFile, BOOL bFlag);
    // 0xB88CB0: load now from a packed file path (synchronous).
    int LoadFromFileSync(IFileManager* pFM, const LString& path, BOOL bFlag);

public:
    IDirect3DTexture9* m_pLoadedTexture;   // +0x04 published by the loader thread (interlocked)
    IDirect3DTexture9* m_pTexture;         // +0x08 consumer-side texture
    IFileManager*      m_pFileManager;     // +0x0C
    DWORD              m_dwFileOffset;      // +0x10
    LString            m_strPath;          // +0x14
    BYTE               m_bFlag;            // +0x30 cube / alt-create flag
    BYTE               m_pad31[3];         // +0x31
    int                m_nLOD;             // +0x34
    CRITICAL_SECTION   m_cs;               // +0x38 guards the mutable request fields
    volatile LONG      m_nState;           // +0x50 ETextureState
};

C_ASSERT(sizeof(CTextureRuntime) == (sizeof(void*) == 8 ? 128 : 0x54));
C_ASSERT(offsetof(CTextureRuntime, m_pLoadedTexture) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CTextureRuntime, m_pTexture) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CTextureRuntime, m_pFileManager) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CTextureRuntime, m_dwFileOffset) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CTextureRuntime, m_strPath) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(offsetof(CTextureRuntime, m_bFlag) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(CTextureRuntime, m_nLOD) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(offsetof(CTextureRuntime, m_cs) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(offsetof(CTextureRuntime, m_nState) == (sizeof(void*) == 8 ? 120 : 0x50));
