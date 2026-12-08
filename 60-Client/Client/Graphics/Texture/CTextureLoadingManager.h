#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>            // IDirect3DDevice9, IDirect3DTexture9
#include <map>
#include <set>                // the client std::allocator: the LOCKED pool (frees via 0x40F7B0), since the
                              // loader thread and the main thread both allocate nodes; LMap/LSet (unlocked) corrupt it

class IFileManager;          // 10-Library/GFXFileManager/FileManager.h
class CTextureRuntime;       // CTextureRuntime.h
struct STextureLoadRequest;  // STextureLoadRequest.h

// Number of resource file-manager slots (THREADTEXTURE_FMTYPE_NUM). rtloading.cpp.
#define THREADTEXTURE_FMTYPE_NUM 5

// CTextureLoadingManager (provisional name; no RTTI/vftable/base). rtloading.cpp. The background
// texture-loading service: an embedded member of CGame at +0x5CC and the singleton behind
// g_pRTTextureLoadingManager. Runtimes register with it; RequestLoad / ResetTexture post work into
// m_mapWork and wake a worker thread which creates/releases device textures off the main thread.
//
// m_mapWork value semantics: NULL = "load this runtime's texture"; non-NULL = "dispose (Release)
// this texture".
class CTextureLoadingManager
{
public:
    // 0xB8BBC0 / 0xB8B410.
    CTextureLoadingManager();
    ~CTextureLoadingManager();

    // 0xB87680 / 0xB87690: the render device (interlocked, not AddRef'd).
    void              SetDevice(IDirect3DDevice9* pDev);
    IDirect3DDevice9* GetDevice();

    // 0xB876B0 / 0xB87700: per-type resource file managers (index asserted 0..4).
    void          SetFileManagerByIndex(UINT nFMType, IFileManager* pFM);
    IFileManager* GetFileManagerByIndex(int nFMType);

    // 0xB8ABF0 / 0xB8AC30: registry of live runtimes.
    void RegisterRuntimeTexture(CTextureRuntime* pRT);
    void UnregisterRuntimeTexture(CTextureRuntime* pRT);

    // 0xB8ACB0 / 0xB8AD80: post a load / disposal of a runtime's texture.
    void QueueTextureLoad(CTextureRuntime* pRT);
    void QueueTextureDisposal(CTextureRuntime* pRT);

    // 0xB8AEF0: drop every pending load and release every queued disposal (device lost/reset).
    void ClearQueuedTextures();

    // 0xB8B5D0: drain m_mapWork once (the worker thread body).
    void ProcessTextureWorkBatch();

private:
    // 0xB87640.
    BYTE* EnsureScratchCapacity(size_t n);
    // 0xB8AE70: copy a registered runtime's load request out (TRUE if still loading).
    BOOL  CopyRegisteredLoadRequest(CTextureRuntime* pRT, STextureLoadRequest* pOut);
    // 0xB88420: open the archive file and build the device texture for one request.
    IDirect3DTexture9* OpenAndCreateRuntimeTexture(IDirect3DDevice9* pDev, STextureLoadRequest* pReq);
    // 0xB87F20: build a texture from an open DDJ stream (worker-thread version, uses the manager
    // scratch buffer).
    IDirect3DTexture9* CreateTextureFromDDJStream(IDirect3DDevice9* pDev, IFileManager* pFM, HANDLE hFile, BOOL bFlag);
    // 0xB8BB40: spin up the worker thread (event + CS + CreateThread).
    void  StartTextureLoadingWorker();

public:
    IDirect3DDevice9*                                  m_pDevice;                             // +0x00
    std::map<CTextureRuntime*, IDirect3DTexture9*>   m_mapWork;                             // +0x04
    std::set<CTextureRuntime*>                       m_setRegistry;                         // +0x10
    CRITICAL_SECTION                                   m_csWork;                              // +0x1C
    CRITICAL_SECTION                                   m_csRegistry;                          // +0x34
    IFileManager*                                      m_apFileManager[THREADTEXTURE_FMTYPE_NUM]; // +0x4C
    size_t                                             m_nScratchCapacity;                    // +0x60
    BYTE*                                              m_pScratchBuffer;                      // +0x64
};

C_ASSERT(sizeof(CTextureLoadingManager) == 0x68);
C_ASSERT(offsetof(CTextureLoadingManager, m_mapWork)       == 0x04);
C_ASSERT(offsetof(CTextureLoadingManager, m_setRegistry)   == 0x10);
C_ASSERT(offsetof(CTextureLoadingManager, m_csWork)        == 0x1C);
C_ASSERT(offsetof(CTextureLoadingManager, m_csRegistry)    == 0x34);
C_ASSERT(offsetof(CTextureLoadingManager, m_apFileManager) == 0x4C);
C_ASSERT(offsetof(CTextureLoadingManager, m_nScratchCapacity) == 0x60);
C_ASSERT(offsetof(CTextureLoadingManager, m_pScratchBuffer)   == 0x64);

// 0x110F5E8: the singleton, set in the ctor, consumed by CTextureRuntime and the worker thread.
extern CTextureLoadingManager* g_pRTTextureLoadingManager;
// 0xB8BAC0: the worker thread procedure.
DWORD WINAPI TextureLoadingThreadProc(LPVOID);
// 0xB87750: raise the stop flag and wake the worker.
void WakeTextureLoadingWorker();
