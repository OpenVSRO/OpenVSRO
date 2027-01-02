#include "client/renderer/GfxTexture.h"
#include "client/renderer/GfxTypes.h"
#include "CTextureLoadingManager.h"
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)
#include "CTextureRuntime.h"
#include "SDDJRecord.h"
#include "STextureLoadRequest.h"
#include "GFXFileManager/FileManager.h"   // IFileManager
#ifndef OPENVSRO_CLIENT_RENDERER_DX11
#include <d3dx9.h>                         // D3DXIMAGE_INFO + the texture-from-memory creators
#endif
#include <stdlib.h>                        // malloc / free (operator new maps to malloc in this CRT)
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
#include "DDJPayloadCache.h"
#endif

// Assert / log helpers (static-linked in the exe).

static const char s_szRtLoadingFile[] = ".\\rtloading.cpp";

// ------------------------------------------------------------------------------------------------
// Globals (addresses in comments; never raw g_dword_XXXX).
// ------------------------------------------------------------------------------------------------
CTextureLoadingManager* g_pRTTextureLoadingManager = NULL;   // 0x110F5E8
HANDLE                   g_hTextureLoadEvent        = NULL;   // 0x110F5EC (auto-reset)
volatile LONG            g_lTextureLoaderStopFlag   = 0;      // 0x110F5F0
// The worker thread, kept so the destructor can wait for it (the original does not keep it).
static HANDLE            s_hTextureLoadThread       = NULL;

// ------------------------------------------------------------------------------------------------
// Worker thread
// ------------------------------------------------------------------------------------------------

// 0xB8BAC0
DWORD WINAPI TextureLoadingThreadProc(LPVOID)
{
    for (WaitForSingleObject(g_hTextureLoadEvent, INFINITE);
         g_lTextureLoaderStopFlag == 0;
         WaitForSingleObject(g_hTextureLoadEvent, INFINITE))
    {
        g_pRTTextureLoadingManager->ProcessTextureWorkBatch();
    }
    return 0;
}

// 0xB87750
void WakeTextureLoadingWorker()
{
    InterlockedExchange(&g_lTextureLoaderStopFlag, 1);
    SetEvent(g_hTextureLoadEvent);
}

// ------------------------------------------------------------------------------------------------
// Construction / destruction
// ------------------------------------------------------------------------------------------------

// 0xB8BB40
void CTextureLoadingManager::StartTextureLoadingWorker()
{
    g_hTextureLoadEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    InitializeCriticalSection(&m_csWork);   // quirk: m_csWork is init here, not in the ctor body
    InterlockedExchange(&g_lTextureLoaderStopFlag, 0);
    DWORD dwThreadId = 0;
    HANDLE hThread = CreateThread(NULL, 0, TextureLoadingThreadProc, NULL, 0, &dwThreadId);
    if (!hThread)
        BSAssertDialog(743, s_szRtLoadingFile, "hThread");
    s_hTextureLoadThread = hThread;
}

// 0xB8BBC0
CTextureLoadingManager::CTextureLoadingManager()
{
    // m_mapWork / m_setRegistry self-construct (real pooled containers).
    if (g_pRTTextureLoadingManager != NULL)
        BSAssertDialog(428, s_szRtLoadingFile, "g_pRTTextureLoadingManager == NULL");
    g_pRTTextureLoadingManager = this;

    m_pDevice          = NULL;
    m_nScratchCapacity = 0;
    m_pScratchBuffer   = NULL;
    for (int i = 0; i < THREADTEXTURE_FMTYPE_NUM; ++i)
        m_apFileManager[i] = NULL;

    InitializeCriticalSection(&m_csRegistry);
    StartTextureLoadingWorker();
}

// 0xB8B410
CTextureLoadingManager::~CTextureLoadingManager()
{
    WakeTextureLoadingWorker();
    // The worker finishes its batch before the members go (the original does not wait for it).
    if (s_hTextureLoadThread)
    {
        WaitForSingleObject(s_hTextureLoadThread, INFINITE);
        CloseHandle(s_hTextureLoadThread);
        s_hTextureLoadThread = NULL;
    }
    if (g_hTextureLoadEvent)
    {
        CloseHandle(g_hTextureLoadEvent);
        g_hTextureLoadEvent = NULL;
    }
    ClearQueuedTextures();
    if (m_pScratchBuffer)
    {
        free(m_pScratchBuffer);
        m_pScratchBuffer   = NULL;
        m_nScratchCapacity = 0;
    }
    // m_setRegistry and m_mapWork destroy themselves (member dtors free their nodes). The critical
    // sections and g_pRTTextureLoadingManager stay as in the original: a CTextureRuntime destroyed
    // after the manager still goes through them.
}

// ------------------------------------------------------------------------------------------------
// Device / file-manager accessors
// ------------------------------------------------------------------------------------------------

// 0xB87680
void CTextureLoadingManager::SetDevice(GfxDevice* pDev)
{
    InterlockedExchangePointer((void* volatile*)&m_pDevice, pDev);
}

// 0xB87690
GfxDevice* CTextureLoadingManager::GetDevice()
{
    return m_pDevice;   // interlocked-read idiom reduces to a volatile read
}

// 0xB876B0
void CTextureLoadingManager::SetFileManagerByIndex(UINT nFMType, IFileManager* pFM)
{
    if (nFMType >= THREADTEXTURE_FMTYPE_NUM)
        BSAssertDialog(514, s_szRtLoadingFile, "(nFMType >= 0) && ( nFMType < THREADTEXTURE_FMTYPE_NUM)");
    InterlockedExchangePointer((void* volatile*)&m_apFileManager[nFMType], pFM);
}

// 0xB87700
IFileManager* CTextureLoadingManager::GetFileManagerByIndex(int nFMType)
{
    if ((unsigned)nFMType >= THREADTEXTURE_FMTYPE_NUM)
        BSAssertDialog(521, s_szRtLoadingFile, "(nFMType >= 0) && ( nFMType < THREADTEXTURE_FMTYPE_NUM)");
    return m_apFileManager[nFMType];
}

// ------------------------------------------------------------------------------------------------
// Registry
// ------------------------------------------------------------------------------------------------

// 0xB8ABF0
void CTextureLoadingManager::RegisterRuntimeTexture(CTextureRuntime* pRT)
{
    EnterCriticalSection(&m_csRegistry);
    m_setRegistry.insert(pRT);
    LeaveCriticalSection(&m_csRegistry);
}

// 0xB8AC30
void CTextureLoadingManager::UnregisterRuntimeTexture(CTextureRuntime* pRT)
{
    EnterCriticalSection(&m_csRegistry);
    std::set<CTextureRuntime*>::iterator it = m_setRegistry.find(pRT);
    if (it == m_setRegistry.end())
        BSAssertDialog(506, s_szRtLoadingFile, "itFind != m_sListRTTexture.end()");
    else
        m_setRegistry.erase(it);
    LeaveCriticalSection(&m_csRegistry);
}

// ------------------------------------------------------------------------------------------------
// Work queue
// ------------------------------------------------------------------------------------------------

// 0xB8ACB0
void CTextureLoadingManager::QueueTextureLoad(CTextureRuntime* pRT)
{
    EnterCriticalSection(&m_csWork);
    GfxTexture* pDisplaced = NULL;
    std::map<CTextureRuntime*, GfxTexture*>::iterator it = m_mapWork.find(pRT);
    if (it != m_mapWork.end())
    {
        pDisplaced = it->second;
        if (!pDisplaced)
        {
            // A load is already queued for this runtime; nothing to do.
            LeaveCriticalSection(&m_csWork);
            return;
        }
        m_mapWork.erase(it);
    }
    m_mapWork[pRT] = NULL;   // NULL value = "load this runtime's texture"
    LeaveCriticalSection(&m_csWork);

    if (pDisplaced)
        pDisplaced->Release();   // the cancelled disposal's texture, released on the caller thread
    SetEvent(g_hTextureLoadEvent);
}

// 0xB8AD80
void CTextureLoadingManager::QueueTextureDisposal(CTextureRuntime* pRT)
{
    GfxTexture* pTex = pRT->GetTexture();   // quirk: read (and lazy-promote) outside m_csWork
    EnterCriticalSection(&m_csWork);
    GfxTexture* pDisplaced = NULL;
    std::map<CTextureRuntime*, GfxTexture*>::iterator it = m_mapWork.find(pRT);
    if (it != m_mapWork.end())
    {
        GfxTexture* pQueued = it->second;
        if (pQueued)
        {
            if (pQueued == pTex)
            {
                LeaveCriticalSection(&m_csWork);
                return;
            }
            pDisplaced = pQueued;
        }
        m_mapWork.erase(it);
    }
    if (pTex)
        m_mapWork[pRT] = pTex;   // non-NULL value = "dispose (Release) this texture"
    LeaveCriticalSection(&m_csWork);

    if (pDisplaced)
        pDisplaced->Release();
    SetEvent(g_hTextureLoadEvent);
}

// 0xB8AEF0
void CTextureLoadingManager::ClearQueuedTextures()
{
    EnterCriticalSection(&m_csWork);
    for (std::map<CTextureRuntime*, GfxTexture*>::iterator it = m_mapWork.begin();
         it != m_mapWork.end(); ++it)
    {
        if (it->second)
            it->second->Release();
    }
    m_mapWork.clear();   // pending loads are dropped (their runtimes stay in state TEX_LOADING)
    LeaveCriticalSection(&m_csWork);
}

// ------------------------------------------------------------------------------------------------
// Worker batch
// ------------------------------------------------------------------------------------------------

// 0xB8AE70
BOOL CTextureLoadingManager::CopyRegisteredLoadRequest(CTextureRuntime* pRT, STextureLoadRequest* pOut)
{
    EnterCriticalSection(&m_csRegistry);
    if (m_setRegistry.find(pRT) == m_setRegistry.end())
    {
        LeaveCriticalSection(&m_csRegistry);
        return FALSE;
    }
    pRT->SnapshotLoadRequest(pOut);
    if (!pRT->IsLoading())
    {
        LeaveCriticalSection(&m_csRegistry);    // the original keeps the section (a deadlock)
        return FALSE;
    }
    LeaveCriticalSection(&m_csRegistry);
    return TRUE;
}

// 0xB8B5D0
void CTextureLoadingManager::ProcessTextureWorkBatch()
{
    std::set<CTextureRuntime*>   setLoads;
    std::set<GfxTexture*> setDispose;

    EnterCriticalSection(&m_csWork);
    if (m_mapWork.empty())
    {
        LeaveCriticalSection(&m_csWork);
        return;
    }
    for (std::map<CTextureRuntime*, GfxTexture*>::iterator it = m_mapWork.begin();
         it != m_mapWork.end(); ++it)
    {
        if (it->second)
            setDispose.insert(it->second);   // collapse duplicate disposals
        else
            setLoads.insert(it->first);
    }
    m_mapWork.clear();
    LeaveCriticalSection(&m_csWork);

    for (std::set<GfxTexture*>::iterator itd = setDispose.begin(); itd != setDispose.end(); ++itd)
        (*itd)->Release();

    if (!setLoads.empty())
    {
        GfxDevice* pDev = GetDevice();
        STextureLoadRequest req;
        STextureLoadRequest reqNow;
        for (std::set<CTextureRuntime*>::iterator itl = setLoads.begin(); itl != setLoads.end(); ++itl)
        {
            CTextureRuntime* pRT = *itl;
            if (CopyRegisteredLoadRequest(pRT, &req))
            {
                GfxTexture* tex = OpenAndCreateRuntimeTexture(pDev, &req);
                if (tex)
                {
                    EnterCriticalSection(&m_csRegistry);
                    BOOL bSameRequest = FALSE;
                    if (m_setRegistry.find(pRT) != m_setRegistry.end() && pRT->IsLoading())
                    {
                        // A runtime registered at pRT's old address meanwhile (or a new request of
                        // the same runtime) gets the texture only when it asks for the same file.
                        pRT->SnapshotLoadRequest(&reqNow);
                        bSameRequest = reqNow.pFileManager == req.pFileManager
                                    && reqNow.dwOffset == req.dwOffset
                                    && reqNow.bFlag == req.bFlag
                                    && reqNow.strPath == req.strPath;
                    }
                    if (!bSameRequest)
                    {
                        LeaveCriticalSection(&m_csRegistry);
                        tex->Release();
                    }
                    else
                    {
                        pRT->SetLoadedTexture(tex);
                        LeaveCriticalSection(&m_csRegistry);
                    }
                }
            }
        }
    }
}

// ------------------------------------------------------------------------------------------------
// Texture creation (worker-thread, manager scratch buffer)
// ------------------------------------------------------------------------------------------------

// 0xB87640
BYTE* CTextureLoadingManager::EnsureScratchCapacity(size_t n)
{
    if (n > m_nScratchCapacity)
    {
        if (m_pScratchBuffer)
            free(m_pScratchBuffer);
        m_pScratchBuffer   = (BYTE*)malloc(n);   // ::operator new -> malloc in this CRT
        m_nScratchCapacity = 0;
        if (m_pScratchBuffer)
            m_nScratchCapacity = n;
    }
    return m_pScratchBuffer;
}

// 0xB87F20
GfxTexture* CTextureLoadingManager::CreateTextureFromDDJStream(GfxDevice* pDev, IFileManager* pFM, HANDLE hFile, BOOL bFlag)
{
    if (hFile == INVALID_HANDLE_VALUE)
        return NULL;

    DWORD dwSize = 0;
    DWORD dwRead = 0;
    if (!pFM->Read(hFile, &dwSize, 4, &dwRead) || dwRead != 4
        || dwSize <= SDDJRecord::HEADER_SIZE || dwSize > 0x7fffffffu)
        return NULL;
    BYTE* pBuf = EnsureScratchCapacity(dwSize);
    if (!pBuf)
        return NULL;
    SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(pBuf);
    const DWORD dwBody = dwSize - (DWORD)sizeof(pRecord->nSize);
    if (!pFM->Read(hFile, &pRecord->dwResourceType, dwBody, &dwRead)
        || dwRead < (DWORD)sizeof(pRecord->dwResourceType))
        return NULL;
    // Some shipped packs overstate nSize; record the bytes actually read so GetImageSize bounds the DDS.
    pRecord->nSize = (LONG)(dwRead + (DWORD)sizeof(pRecord->nSize));
    const UINT nLen = pRecord->GetImageSize();
    if (nLen == 0)
        return NULL;

    BYTE* pData  = pRecord->abyImage;                      // image bytes after the size + type dwords

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    // CreateFromDDS validates the DDS header itself; D3DX image info is unused here.
    GfxTexture* pTex = CD3D11Texture::CreateFromDDS(pDev, pData, nLen, bFlag != FALSE, false);
    if (!pTex)
    {
        char szName[512];
        pFM->GetFileName(hFile, szName, 512);             // slot 34
        BSDebugOutput("DDJCreateTextureHForMThread Error - %s", szName);
    }
    return pTex;
#else
    DWORD dwType = pRecord->dwResourceType;                // D3DRESOURCETYPE tag
    D3DXIMAGE_INFO info = { 0, 0, 0, 1, D3DFMT_DXT1, D3DRTYPE_TEXTURE, D3DXIFF_DDS };
    if (FAILED(D3DXGetImageInfoFromFileInMemory(pData, nLen, &info)))
    {
        char szName[512];
        pFM->GetFileName(hFile, szName, 512);             // slot 34
        BSDebugOutput("DDJCreateTextureHForMThread Error - %s", szName);
        return NULL;
    }

    GfxTexture* pTex = NULL;
    HRESULT hr = E_FAIL;
    switch (dwType)
    {
    case D3DRTYPE_TEXTURE:        // 3
        if (bFlag)
            hr = D3DXCreateTextureFromFileInMemory(pDev, pData, nLen, &pTex);
        else
            hr = D3DXCreateTextureFromFileInMemoryEx(pDev, pData, nLen, info.Width, info.Height,
                                                     info.MipLevels, 0, info.Format, D3DPOOL_MANAGED,
                                                     D3DX_DEFAULT, D3DX_DEFAULT, 0, &info, NULL, &pTex);
        break;
    case D3DRTYPE_VOLUMETEXTURE:  // 4
        hr = D3DXCreateVolumeTextureFromFileInMemory(pDev, pData, nLen, (GfxVolumeTexture**)&pTex);
        break;
    case D3DRTYPE_CUBETEXTURE:    // 5
        hr = D3DXCreateCubeTextureFromFileInMemory(pDev, pData, nLen, (GfxCubeTexture**)&pTex);
        break;
    default:
        return NULL;
    }
    return SUCCEEDED(hr) ? pTex : NULL;
#endif
}

// 0xB88420
GfxTexture* CTextureLoadingManager::OpenAndCreateRuntimeTexture(GfxDevice* pDev, STextureLoadRequest* pReq)
{
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    {
        CDDJPayloadCache& cache = GetDDJPayloadCache();
        size_t nRecordSize = 0;
        BYTE* pCached = EnsureScratchCapacity(cache.MaxEntryBytes());
        if (pCached && cache.Copy(pReq->pFileManager, pReq->strPath.c_str(), pReq->dwOffset,
                                  pCached, m_nScratchCapacity, &nRecordSize))
        {
            SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(pCached);
            GfxTexture* pTex = CD3D11Texture::CreateFromDDS(pDev, pRecord->abyImage,
                                                            pRecord->GetImageSize(),
                                                            pReq->bFlag != FALSE, false);
            if (pTex)
                pTex->SetLOD((DWORD)pReq->nLOD);
            return pTex;
        }
    }
#endif
    HANDLE hFile = pReq->pFileManager->Open(pReq->strPath.c_str(), 0x80000000 /*GENERIC_READ*/, 0); // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
        return NULL;

    GfxTexture* pTex = NULL;
    if (pReq->dwOffset)
    {
        if (pReq->pFileManager->Seek(hFile, (LONG)pReq->dwOffset, 0) == pReq->dwOffset)   // slot 38
            pTex = CreateTextureFromDDJStream(pDev, pReq->pFileManager, hFile, pReq->bFlag);
    }
    else
    {
        BYTE  header[12];
        DWORD dwRead = 0;
        if (pReq->pFileManager->Read(hFile, header, 12, &dwRead) && dwRead != 0)          // slot 18
        {
            // Require the big-endian 'JMXV' magic in the first dword.
            DWORD dwMagic = ((DWORD)header[0] << 24) | ((DWORD)header[1] << 16)
                          | ((DWORD)header[2] << 8)  | (DWORD)header[3];
            if (dwMagic == 0x4A4D5856)   // 'JMXV'
                pTex = CreateTextureFromDDJStream(pDev, pReq->pFileManager, hFile, pReq->bFlag);
        }
    }
    pReq->pFileManager->Close(hFile);   // slot 17
    if (pTex)
        pTex->SetLOD((DWORD)pReq->nLOD);
#ifdef OPENVSRO_CLIENT_RENDERER_DX11
    if (pTex && m_pScratchBuffer)
    {
        SDDJRecord* pRecord = reinterpret_cast<SDDJRecord*>(m_pScratchBuffer);
        const LONG nRecordSize = pRecord->nSize;
        if (nRecordSize > (LONG)SDDJRecord::HEADER_SIZE && (size_t)nRecordSize <= m_nScratchCapacity)
            GetDDJPayloadCache().Insert(pReq->pFileManager, pReq->strPath.c_str(), pReq->dwOffset,
                                        pRecord, (size_t)nRecordSize);
    }
#endif
    return pTex;
}
