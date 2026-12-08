#include "AsyncRequestQueue.h"

#include "Client/Graphics/Texture/CFTPRuntimeTexture.h"

// 0xD653B0 (static initialiser of 0x00EE7604)
SAsyncRequestQueue::SAsyncRequestQueue()
    : m_lField00(-1), m_lPending(0)
{
    InitializeCriticalSection(&m_cs);
    m_hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    ResetEvent(m_hEvent);
}

// 0x4FEBC0
void SAsyncRequestQueue::Enqueue(CFTPRuntimeTexture* pTexture)
{
    EnterCriticalSection(&m_cs);
    m_requests.push_back(pTexture);
    InterlockedIncrement(&m_lPending);
    SetEvent(m_hEvent);
    LeaveCriticalSection(&m_cs);
}

// 0x5007D0
BOOL SAsyncRequestQueue::Pop(CFTPRuntimeTexture** ppTexture)
{
    WaitForSingleObject(m_hEvent, INFINITE);
    EnterCriticalSection(&m_cs);
    *ppTexture = NULL;
    if (m_requests.empty())
    {
        LeaveCriticalSection(&m_cs);
        return FALSE;
    }
    *ppTexture = m_requests.front();
    m_requests.pop_front();
    if (*ppTexture)
        (*ppTexture)->AddRef();
    InterlockedDecrement(&m_lPending);
    LeaveCriticalSection(&m_cs);
    return TRUE;
}

// 0x5002D0
void SAsyncRequestQueue::RemoveAll(const CFTPRuntimeTexture* pTexture)
{
    EnterCriticalSection(&m_cs);
    if (!m_requests.empty())
    {
        LList<CFTPRuntimeTexture*>::Type::iterator it = m_requests.begin();
        while (it != m_requests.end())
        {
            if (*it == pTexture)
            {
                it = m_requests.erase(it);
                InterlockedDecrement(&m_lPending);
            }
            else
            {
                ++it;
            }
        }
    }
    LeaveCriticalSection(&m_cs);
}
