#pragma once

// AsyncRequestQueue.h: the request queue of the texture download thread (global 0x00EE7604; no RTTI, name
// ours). Static initialiser 0xD653B0: the list empty, the critical section created, a manual-reset event
// created and reset.

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"          // LList

class CFTPRuntimeTexture;

struct SAsyncRequestQueue
{
    SAsyncRequestQueue();

    // 0x4FEBC0 (thiscall): append pTexture under the critical section, count it and wake the
    // thread. A NULL texture is the shutdown message.
    void Enqueue(CFTPRuntimeTexture* pTexture);
    // 0x5007D0 (thiscall): wait for the event, then take the oldest request into *ppTexture (given one
    // reference). 0 when the list is empty (*ppTexture is NULL).
    BOOL Pop(CFTPRuntimeTexture** ppTexture);
    // 0x5002D0 (thiscall): drop every request of pTexture from the list.
    void RemoveAll(const CFTPRuntimeTexture* pTexture);

    LONG                                 m_lField00;     // +0x00 -1, never read in the client
    LONG                                 m_lPending;     // +0x04 the requests in the list (interlocked)
    LList<CFTPRuntimeTexture*>::Type     m_requests;     // +0x08
    HANDLE                               m_hEvent;       // +0x14
    CRITICAL_SECTION                     m_cs;           // +0x18
};

C_ASSERT(offsetof(SAsyncRequestQueue, m_lPending) == 0x04);
C_ASSERT(offsetof(SAsyncRequestQueue, m_requests) == 0x08);
C_ASSERT(offsetof(SAsyncRequestQueue, m_hEvent) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(SAsyncRequestQueue, m_cs) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(sizeof(SAsyncRequestQueue) == (sizeof(void*) == 8 ? 72 : 0x30));
