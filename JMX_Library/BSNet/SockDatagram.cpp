#include "SockDatagram.h"

#include <string.h>

#include "BSLib/thread/System.h"
#include "BSLib/thread/Task.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngine.h"
#include "BSNet/QueMT.h"
#include "BSNet/SockPool.h"
#include "BSNet/SockStream.h"

CSockDatagram::CSockDatagram()
{
    m_pPool = NULL;
    m_pTask = NULL;
    memset(&m_FromAddr, 0, sizeof(m_FromAddr));
    m_nKind = SOCK_KIND_DATAGRAM;
}

CSockDatagram::~CSockDatagram()
{
    Close();
}

BOOL CSockDatagram::Open(WORD wPort)
{
    CSingleLockBS lock(&m_cs, TRUE);
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(wPort);
    return m_Socket.Open(NetEngine_Cast(g_pNetEngine)->m_IoContext, &addr, wPort > 0);
}

int CSockDatagram::Close()
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_Socket.Close();
    m_pTask = NULL;
    return 0;
}

int CSockDatagram::Send(const sockaddr* pTo, CMsg* pMsg)
{
    CSingleLockBS lock(&m_cs, TRUE);
    BeginIo();
    if (m_Socket.AsyncSendTo(pMsg->PtrAt(0), pMsg->m_wWritePos, (const sockaddr_in*)pTo, this, pMsg))
        return 0;
    EndIo();
    g_pNetEngine->ReleaseMsg(pMsg);
    return SOCK_ERR_FAILED;
}

BOOL CSockDatagram::StartReceive()
{
    CSingleLockBS lock(&m_cs, TRUE);
    return PostRecvFrom() == 0;
}

int CSockDatagram::PostRecvFrom()
{
    BeginIo();
    if (m_Socket.AsyncRecvFrom(m_aRecv, sizeof(m_aRecv), &m_FromAddr, this))
        return 0;
    EndIo();
    return SOCK_ERR_FAILED;
}

void CSockDatagram::OnNetIo(int nOp, void* pContext, bool bOk, DWORD dwBytes)
{
    if (nOp == NET_IO_SEND)
    {
        g_pNetEngine->ReleaseMsg((CMsg*)pContext);
    }
    else
    {
        CSingleLockBS lock(&m_cs, TRUE);
        // Not in the original (fix): it received nothing any more after the first bad datagram, or
        // after a send that the receiver's host refused.
        if (bOk && m_pTask && m_Socket.IsOpen())
            DispatchDatagram(dwBytes);
        PostRecvFrom();
    }
    EndIo();
}

// SockDatagram_DispatchRecvMsg, SockDatagram_ParseRecvHeader: passes the messages of the datagram in
// m_aRecv to the task. The rest of the datagram is dropped at the first bad one.
void CSockDatagram::DispatchDatagram(DWORD dwBytes)
{
    const BYTE* p = m_aRecv;
    while (dwBytes >= MSG_HEADER_SIZE)
    {
        WORD wSizeField;
        memcpy(&wSizeField, p, sizeof(wSizeField));
        const DWORD dwTotal = (wSizeField & MSG_SIZE_MASK) + MSG_HEADER_SIZE;
        // Datagrams are never encrypted.
        if ((wSizeField & MSG_ENCRYPTED) || dwTotal > dwBytes)
            return;

        CMsg* pMsg = g_pNetEngine->AllocMsg(FALSE);
        if (!pMsg)
            return;
        if (dwTotal > MSG_INLINE_BUF_SIZE)
            pMsg->AllocLargeBuffer(dwTotal);
        memcpy(pMsg->PtrAt(0), p, dwTotal);
        pMsg->m_wReadPos = MSG_HEADER_SIZE;
        pMsg->m_wWritePos = (WORD)dwTotal;
        pMsg->m_Addr = m_FromAddr;
        if (!m_pTask->m_pQueue || !m_pTask->m_pQueue->Push(pMsg))
        {
            g_pNetEngine->ReleaseMsg(pMsg);
            return;
        }
        p += dwTotal;
        dwBytes -= dwTotal;
    }
}

// DatagramSocket_SetOwnerLocked
void CSockDatagram::SetTask(CTask* pTask)
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_pTask = pTask;
}

BOOL NETENGINE_DATAGRAM::CreateDatagramSocket(WORD wPort)
{
    NETENGINE_DATAGRAM* pDatagram = this;
    CTaskManager* pTaskManager = CSystem::GetInstance()->m_pTaskManager;
    CTask* pTask = pTaskManager->FindTask(pDatagram->dwTaskID);
    if (!pTask)
        return FALSE;

    pDatagram->pSocket = NetEngine_GetDatagramPool(g_pNetEngine)->Alloc();
    if (pDatagram->pSocket)
        pDatagram->pSocket->m_pPool = NetEngine_GetDatagramPool(g_pNetEngine);
    if (!pDatagram->pSocket || !pDatagram->pSocket->Open(wPort))
    {
        pDatagram->ReleaseSocket();
        return FALSE;
    }
    pDatagram->pSocket->SetTask(pTask);

    CTask* pPeerTask = CSystem::GetInstance()->m_pTaskManager->FindTask(g_dwNetDatagramTaskID);
    if (!pPeerTask || !pPeerTask->GetJob())
    {
        pDatagram->ReleaseSocket();
        return FALSE;
    }
    if (!pDatagram->pSocket->StartReceive())
        return FALSE;
    return g_pNetEngine->StartProactorWorkers(g_dwNetDatagramTaskID, 1, 0, 0, 0, NULL) != FALSE;
}

int NETENGINE_DATAGRAM::SendDatagram(const sockaddr* pTo, CMsg* pMsg)
{
    if (!pSocket || !pTo || !pMsg)
        return SOCK_ERR_NULL;
    // Neither send path takes an extra reference. A failed send may release pMsg.
    return pSocket->Send(pTo, pMsg);
}
