#include "AsyncTextureList.h"

#include <d3dx9tex.h>               // D3DXCreateTextureFromFileA (0xAAB91D)
#include <stdio.h>
#include <string.h>

#include "CFTPRuntimeTexture.h"
#include "CRStateMgr.h"             // g_RStateMgr (0x01112428): the D3D9 device
#include "ClientFileHelpers.h"      // FileTailEquals / PrepareWorkingDirectory
#include "CSimpleFTP.h"             // the download thread's FTP client
#include "CGame.h"                  // g_Game.m_settings: the FTP host and folder
#include "MsgStreamBuffer.h"
#include "IndexedBitmap.h"          // WriteIndexedBmpWithTag (0x4FB2A0)

namespace
{
    // The timeout of a texture whose request ran out.
    const DWORD kRetryTimeoutMs = 60000;
    const DWORD kRetryAfterErrorMs = 5000;

    const WORD OP_CREST_PICTURE = 0x7582;
    const int  CREST_BYTES = 256;
    const BYTE CREST_OF_GUILD = 1, CREST_OF_UNION = 2;

    // The names of CGuildManager::UpdateGuildEmblems: "G<shard>_<id>_<revision>.crb", with an A for unions.
    bool ReadCrestName(const LString& strName, BYTE* pbyOf, DWORD* pdwId, DWORD* pdwRevision)
    {
        char  chOf = 0;
        DWORD dwShard = 0;
        if (sscanf_s(strName.c_str(), "%c%u_%u_%u.crb", &chOf, 1, &dwShard, pdwId, pdwRevision) != 4)
            return false;
        *pbyOf = chOf == 'G' ? CREST_OF_GUILD : CREST_OF_UNION;
        return true;
    }

    void AskForCrest(CFTPRuntimeTexture* pTexture)
    {
        BYTE  byOf;
        DWORD dwId, dwRevision;
        if (!ReadCrestName(pTexture->m_strName, &byOf, &dwId, &dwRevision) || !BeginNetRequest(OP_CREST_PICTURE, FALSE))
            return;
        CMsgStreamBuffer msg(OP_CREST_PICTURE);
        msg.BeginWrite();
        msg << byOf << dwId << dwRevision;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
}

// 0x00EE7604 (static initialiser 0xD653B0)
SAsyncRequestQueue g_asyncRequestQueue;

// 0x00EE7634
LSet<CFTPRuntimeTexture*>::Type g_setAsyncTextures;

CRITICAL_SECTION g_csDownloadThread;    // 0x00EE75D4
HANDLE g_hDownloadThread;               // 0x00EE75F0
DWORD g_dwDownloadThreadId;             // 0x00EE75F4
LString g_strDownloadDir;               // 0x00EAEB90
LString g_strFtpUrl;                    // 0x00EAEB74

// 0x4FFB50
void UpdateAsyncObjects(DWORD dwElapsedMs)
{
    if (g_setAsyncTextures.empty() || !dwElapsedMs)
        return;

    LSet<CFTPRuntimeTexture*>::Type::iterator it = g_setAsyncTextures.begin();
    while (it != g_setAsyncTextures.end())
    {
        CFTPRuntimeTexture* pTexture = *it;
        if (pTexture->GetTexture())
        {
            g_setAsyncTextures.erase(it++);
        }
        else
        {
            if (pTexture->m_dwTimeoutMs <= dwElapsedMs)
            {
                pTexture->m_dwTimeoutMs = kRetryTimeoutMs;
                if (g_strFtpUrl.empty())
                    AskForCrest(pTexture);
                else
                    g_asyncRequestQueue.Enqueue(pTexture);
            }
            else
            {
                pTexture->m_dwTimeoutMs -= dwElapsedMs;
            }
            ++it;
        }
    }
}

// 0x4FFAA0
void ShutdownAsyncObjects()
{
    if (!g_hDownloadThread)
        return;

    g_setAsyncTextures.clear();
    EnterCriticalSection(&g_asyncRequestQueue.m_cs);
    if (!g_asyncRequestQueue.m_requests.empty())
    {
        InterlockedExchange(&g_asyncRequestQueue.m_lPending, 0);
        g_asyncRequestQueue.m_requests.clear();
    }
    LeaveCriticalSection(&g_asyncRequestQueue.m_cs);
    g_asyncRequestQueue.Enqueue(NULL);
    // Wait until the thread is out of its critical section, then delete it.
    EnterCriticalSection(&g_csDownloadThread);
    LeaveCriticalSection(&g_csDownloadThread);
    DeleteCriticalSection(&g_csDownloadThread);
}

// 0x501120
CFTPRuntimeTexture* RequestRemoteTexture(const char* pszFileName, DWORD dwRevision)
{
    if (g_strDownloadDir.empty())
    {
        char szWorkingDir[MAX_PATH];
        PrepareWorkingDirectory(szWorkingDir, MAX_PATH);
        g_strDownloadDir.assign(szWorkingDir, strlen(szWorkingDir));
    }

    // The cache file: the directory and the name cut at its last '_', plus the extension. (A path without
    // any '_' would cut at npos and throw; the names the callers pass carry one.)
    LString strCachePath(g_strDownloadDir);
    strCachePath.append(pszFileName, strlen(pszFileName));
    strCachePath.resize(strCachePath.rfind('_'));
    strCachePath.append(".rd", 3);

    CFTPRuntimeTexture* pTexture = new CFTPRuntimeTexture;
    pTexture->m_strName.assign(pszFileName, strlen(pszFileName));
    pTexture->m_dwParam = dwRevision;
    pTexture->AddRef();

    if (FileTailEquals(strCachePath.c_str(), dwRevision))
    {
        IDirect3DTexture9* pD3DTexture = NULL;
        D3DXCreateTextureFromFileA(g_RStateMgr.m_pDevice, strCachePath.c_str(), &pD3DTexture);
        pTexture->ReplaceTexture(pD3DTexture, 0);
    }
    else
    {
        pTexture->ReplaceTexture(NULL, 0);
        const LString& strFtpHost = g_Game.m_settings.strMarkFtpAddr;
        if (g_strFtpUrl.empty() && !strFtpHost.empty())
        {
            g_strFtpUrl.assign("ftp://", 6);
            g_strFtpUrl.append(strFtpHost.c_str(), strlen(strFtpHost.c_str()));
        }
        if (g_strFtpUrl.empty())
        {
            g_setAsyncTextures.insert(pTexture);    // not in the original: OnCrestPicture
        }
        else
        {
            g_setAsyncTextures.insert(pTexture);
            if (!g_hDownloadThread)
            {
                InitializeCriticalSection(&g_csDownloadThread);
                g_hDownloadThread = CreateThread(NULL, 0, AsyncTextureDownloadThread, NULL, 0, &g_dwDownloadThreadId);
            }
        }
    }
    return pTexture;
}

void OnCrestPicture(CMsgStreamBuffer* pMsg)
{
    BYTE  byResult = 0, byOf = 0;
    DWORD dwId = 0, dwRevision = 0;
    BYTE  abyPicture[CREST_BYTES];
    *pMsg >> byResult >> byOf >> dwId >> dwRevision;
    const bool bFound = byResult == 1;
    if (bFound)
        pMsg->ReadBytes(abyPicture, sizeof(abyPicture));

    // Every guild of a union waits for the picture of the union with a texture of its own.
    LSet<CFTPRuntimeTexture*>::Type::iterator it = g_setAsyncTextures.begin();
    while (it != g_setAsyncTextures.end())
    {
        CFTPRuntimeTexture* pTexture = *it;
        BYTE  byItsOf;
        DWORD dwItsId, dwItsRevision;
        if (!ReadCrestName(pTexture->m_strName, &byItsOf, &dwItsId, &dwItsRevision) || byItsOf != byOf
            || dwItsId != dwId || dwItsRevision != dwRevision)
        {
            ++it;
            continue;
        }
        if (pTexture->GetTexture())
        {
            g_setAsyncTextures.erase(it++);
            continue;
        }
        ++it;
        if (!bFound)
            continue;       // asked for again after the usual time
        // Another client of the same folder may hold the file right now: then it is asked for again soon.
        pTexture->m_dwTimeoutMs = kRetryAfterErrorMs;
        const LString strFile = g_strDownloadDir + pTexture->m_strName;
        LString strCachePath(strFile);
        strCachePath.resize(strCachePath.rfind('_'));
        strCachePath.append(".rd", 3);
        HANDLE hFile = CreateFileA(strFile.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE)
            continue;
        DWORD dwWritten;
        WriteFile(hFile, abyPicture, sizeof(abyPicture), &dwWritten, NULL);
        CloseHandle(hFile);
        WriteIndexedBmpWithTag(strFile, strCachePath, dwRevision);
        IDirect3DTexture9* pD3DTexture = NULL;
        if (D3DXCreateTextureFromFileA(g_RStateMgr.m_pDevice, strCachePath.c_str(), &pD3DTexture) == D3D_OK)
            pTexture->ReplaceTexture(pD3DTexture, 0);
    }
}

// 0x500590
void ReleaseRequestObject(CFTPRuntimeTexture* pTexture)
{
    g_setAsyncTextures.erase(pTexture);
    g_asyncRequestQueue.RemoveAll(pTexture);

    EnterCriticalSection(&g_asyncRequestQueue.m_cs);
    if (pTexture->ReleaseRef() <= 0)
        delete pTexture;
    LeaveCriticalSection(&g_asyncRequestQueue.m_cs);
}

// 0x500950
DWORD WINAPI AsyncTextureDownloadThread(LPVOID /*pParameter*/)
{
    CSimpleFTP ftp;
    BOOL bConnected = FALSE;
    // The texture handle D3DXCreateTextureFromFileA fills (one variable for the whole thread, as the
    // original's).
    IDirect3DTexture9* pD3DTexture = NULL;
    for (;;)
    {
        // Nothing queued: drop the connection until the next request.
        LONG lPending = 0;
        InterlockedExchange(&lPending, g_asyncRequestQueue.m_lPending);
        if (!lPending)
        {
            bConnected = FALSE;
            ftp.Close();
            ResetEvent(g_asyncRequestQueue.m_hEvent);
        }

        EnterCriticalSection(&g_csDownloadThread);
        CFTPRuntimeTexture* pTexture = NULL;
        if (g_asyncRequestQueue.Pop(&pTexture))
        {
            // The NULL request (ShutdownAsyncObjects) ends the thread.
            if (!pTexture)
            {
                LeaveCriticalSection(&g_csDownloadThread);
                return 0;
            }

            if (!pTexture->GetTexture())
            {
                if (!bConnected && !g_strFtpUrl.empty())
                    bConnected = ftp.Connect(g_strFtpUrl.c_str(), TRUE);
                if (bConnected)
                {
                    const LString strName(pTexture->m_strName);
                    const DWORD   dwRevision = pTexture->m_dwParam;
                    LString strLocalFile(g_strDownloadDir);
                    strLocalFile.append(strName);
                    const LString& strRemoteDir = g_Game.m_settings.strMarkFtpPath;
                    LString strRemoteFile(strRemoteDir.c_str(), strlen(strRemoteDir.c_str()));
                    strRemoteFile.append("/", 1);
                    strRemoteFile.append(strName.c_str(), strlen(strName.c_str()));
                    if (ftp.GetFile(strLocalFile.c_str(), strRemoteFile.c_str(), TRUE))
                    {
                        // The cache file: the directory and the name cut at its last '_', plus ".rd"
                        // (as RequestRemoteTexture looks for it).
                        LString strCachePath(g_strDownloadDir);
                        strCachePath.append(strName);
                        strCachePath.resize(strCachePath.rfind('_'));
                        strCachePath.append(".rd", 3);
                        WriteIndexedBmpWithTag(strLocalFile, strCachePath, dwRevision);
                        if (D3DXCreateTextureFromFileA(g_RStateMgr.m_pDevice, strCachePath.c_str(), &pD3DTexture) == D3D_OK)
                            pTexture->SetLoadedTexture(pD3DTexture);
                    }
                }
            }

            // The thread's reference (taken by Pop).
            EnterCriticalSection(&g_asyncRequestQueue.m_cs);
            if (pTexture->ReleaseRef() <= 0)
                delete pTexture;
            LeaveCriticalSection(&g_asyncRequestQueue.m_cs);
        }
        LeaveCriticalSection(&g_csDownloadThread);
    }
}
