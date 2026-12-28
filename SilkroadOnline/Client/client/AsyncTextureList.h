#pragma once

// AsyncTextureList.h: the pictures (guild emblems) that are still being fetched by FTP: the request side of
// the download thread (free functions and globals, sro_client 0x4FFAA0 .. 0x501120 and the globals 0xEE7604 /
// 0xEE7634 / 0xEAEB74 ...; no names in the binary, names ours) and the download thread (0x500950).

#include <windows.h>

#include "AsyncRequestQueue.h"      // SAsyncRequestQueue
#include "BSLib/PoolStl.h"          // LSet, LString

class CFTPRuntimeTexture;

// 0x00EE7634: the runtime textures waiting for their download (CFTPRuntimeTexture, 0xEE763C = its size).
extern LSet<CFTPRuntimeTexture*>::Type g_setAsyncTextures;

// 0x4FFB50 (cdecl, every frame of the mission update): counts the timeouts of the waiting textures down by
// dwElapsedMs. A texture that has its picture loaded leaves the list; one whose timeout runs out is queued
// for the download thread again and gets 60000 ms. Does nothing without textures or without elapsed time.
void UpdateAsyncObjects(DWORD dwElapsedMs);

// 0x00EE7604: the requests of the download thread.
extern SAsyncRequestQueue g_asyncRequestQueue;
// 0x00EE75D4 / 0x00EE75F0 / 0x00EE75F4: the download thread (created by the first request that needs it)
// and the critical section it is started under.
extern CRITICAL_SECTION g_csDownloadThread;
extern HANDLE g_hDownloadThread;
extern DWORD g_dwDownloadThreadId;
// 0x00EAEB90: the working directory the pictures are cached in (filled by the first request).
extern LString g_strDownloadDir;
// 0x00EAEB74: "ftp://" + the host, once a request found a host to download from.
extern LString g_strFtpUrl;
// The FTP host and the remote folder of the pictures are g_Game.m_settings.strMarkFtpAddr (0x00EED6F8)
// and strMarkFtpPath (0x00EED714), from type.txt.

// 0x500950: the download thread: it takes the queued textures one by one; one without its picture is
// fetched over FTP (the connection made on demand and dropped while the queue is empty) into the download
// directory, converted to the cache file (WriteIndexedBmpWithTag) and loaded. The NULL request ends it.
DWORD WINAPI AsyncTextureDownloadThread(LPVOID pParameter);

// Not in the original: without an FTP host the server of the game is asked for the picture (0x7582, `{BYTE 1 guild or
// 2 alliance, DWORD id, DWORD revision}`). This is its answer, `{BYTE 1, the same, 256 palette indices}`, or `{BYTE 2, the
// same}` when it has none (asked for again a minute later). The picture goes into the same cache file as a downloaded one.
class CMsgStreamBuffer;
void OnCrestPicture(CMsgStreamBuffer* pMsg);

// 0x4FFAA0 (cdecl, at shutdown): when the thread was started, empty the waiting set and the request list,
// post the NULL message that ends the thread and delete its critical section.
void ShutdownAsyncObjects();

// 0x501120 (cdecl): the picture pszFileName of the given revision. The cache file is the download
// directory + the name up to its last '_' + ".rd"; when its tail matches the revision it is loaded as the
// texture. Otherwise the texture starts empty and, with an FTP host known, the request waits in the set for
// the download thread (started on the first such request). The caller holds the one reference.
CFTPRuntimeTexture* RequestRemoteTexture(const char* pszFileName, DWORD dwRevision);

// 0x500590 (cdecl): drop a picture requested with RequestRemoteTexture: out of the set and the request
// list, then give the caller's reference back (the texture is deleted with the last one).
void ReleaseRequestObject(CFTPRuntimeTexture* pTexture);
