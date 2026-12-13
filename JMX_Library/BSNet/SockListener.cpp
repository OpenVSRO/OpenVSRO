#include "SockListener.h"

#include "BSLib/thread/ServiceObject.h"
#include "BSNet/NetEngine.h"
#include "BSNet/SockPool.h"
#include "BSNet/SockStream.h"
#include "BSNet/SockSystem.h"

int CSockListener::ms_nPendingAccepts = 0;

CSockListener::CSockListener()
{
    m_nBacklog = 0x7FFFFFFF;
    m_nKind = SOCK_KIND_LISTENER;
}

CSockListener::~CSockListener()
{
    Close();
}

int CSockListener::Close()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_hSocket != INVALID_SOCKET)
    {
        closesocket(m_hSocket);
        m_hSocket = INVALID_SOCKET;
    }
    return 0;
}

BOOL CSockListener::CreateAndBind(const sockaddr* pAddr)
{
    if (!CreateSocket(SOCK_ROLE_ACCEPTED))
        return FALSE;

    int nOn = 1;
    setsockopt(m_hSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&nOn, 4);
    if (bind(m_hSocket, pAddr, sizeof(sockaddr_in)) == SOCKET_ERROR)
        return FALSE;
    m_nBacklog = 0x7FFFFFFF;
    ms_nPendingAccepts = 0;
    return TRUE;
}

BOOL CSockListener::ListenAndPostAccepts(CServiceObjectSock* pProactor)
{
    if (listen(m_hSocket, m_nBacklog) == SOCKET_ERROR)
    {
        WSAGetLastError();
        return FALSE;
    }
    if (!AttachToProactor(pProactor, (HANDLE)m_hSocket))
        return FALSE;

    CSingleLockBS lock(&m_cs, TRUE);
    if (g_nNetIoModel == 0)
    {
        int nCount = NetEngine_GetAcceptCount(g_pNetEngine);
        if (nCount < 10)
            nCount = 10;
        for (int i = 0; i < nCount; )
        {
            if (PostOneAccept(g_pNetEngine) != TRUE)
                return FALSE;
            ms_nPendingAccepts += 1;
            i += 1;
        }
    }
    return TRUE;
}

// CSockListener_CreateSessionForAccepted
int CSockListener::CreateSessionForAccepted(CSockStream* pSock)
{
    if (!pSock)
        return SOCK_ERR_ACCEPT;
    if (pSock->AcceptPeer(m_hSocket))
        return SOCK_ERR_ACCEPT;
    if (!NetEngine_Cast(g_pNetEngine)->CreateNewSession(pSock,
                                    NetEngine_GetAcceptSessionParam(g_pNetEngine)))
    {
        return SOCK_ERR_ACCEPT;
    }
    return 0;
}

int CSockListener::OnIOCompletion(DWORD, LPOVERLAPPED pOverlapped)
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_hSocket == INVALID_SOCKET)
        return 0;

    int nResult;
    if (g_nNetIoModel == 0)
    {
        CSockStream* pSock = (CSockStream*)((SOCK_OVERLAPPED*)pOverlapped)->pOwner;
        ReplenishAcceptsLocked();
        nResult = CreateSessionForAccepted(pSock);
        if (nResult == SOCK_ERR_ACCEPT)
        {
            // AcceptEx has completed and no receive was posted on failure.
            pSock->CBaseSocket::Close();
            pSock->ReleaseToAcceptPool(g_pNetEngine);
        }
    }
    else
    {
        CSockStream* pSock = NetEngine_GetAcceptPool(g_pNetEngine)->Alloc();
        if (!pSock)
            return SOCK_ERR_ACCEPT;
        nResult = pSock->PrepareAccept(m_hSocket) ? CreateSessionForAccepted(pSock) : SOCK_ERR_ACCEPT;
        if (nResult == SOCK_ERR_ACCEPT)
        {
            pSock->CBaseSocket::Close();
            pSock->ReleaseToAcceptPool(g_pNetEngine);
        }
    }
    return nResult;
}

// CSockListener_ReplenishAcceptsLocked: one AcceptEx completed; post enough new ones to keep
// the configured number pending.
void CSockListener::ReplenishAcceptsLocked()
{
    CSingleLockBS lock(&m_csAccept, TRUE);
    int nTarget = NetEngine_GetAcceptCount(g_pNetEngine);
    if (nTarget < 10)
        nTarget = 10;
    int nPending = --ms_nPendingAccepts;
    int nPost = 0;
    if (nTarget > nPending)
    {
        if (g_nNetIoModel == 0)
            nPost = nTarget - nPending;
        for (; nPost > 0; --nPost)
        {
            if (PostOneAccept(g_pNetEngine) == TRUE)
                ms_nPendingAccepts += 1;
        }
    }
}

BOOL CSockListener::RepostAcceptForSocket(CSockStream* pSock)
{
    if (!pSock->PrepareAccept(m_hSocket))
        return FALSE;
    pSock->ClearCloseStateLocked();
    EnterCriticalSection(&m_csAccept.m_cs);
    ++ms_nPendingAccepts;
    m_csAccept.Unlock();
    return TRUE;
}

BOOL CSockListener::AttachToProactor(CServiceObjectSock* pProactor, HANDLE hHandle)
{
    if (!pProactor)
        return FALSE;
    return pProactor->AssociateHandle(hHandle, this);
}

int CSockListener::ForwardHandlerClosed(CBaseSocket* pSock, DWORD dwReason)
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (pSock->m_nKind == SOCK_KIND_LISTENER)
        return 1;
    return NetEngine_CloseSession(static_cast<CSockStream*>(pSock)->GetOwnerSessionID(),
                                  dwReason);
}
