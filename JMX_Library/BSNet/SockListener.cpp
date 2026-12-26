#include "SockListener.h"

#include "BSNet/NetEngine.h"
#include "BSNet/SockPool.h"
#include "BSNet/SockStream.h"

int CSockListener::ms_nPendingAccepts = 0;

CSockListener::CSockListener()
{
}

CSockListener::~CSockListener()
{
    Close();
}

void CSockListener::Close()
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_Listener.Close();
}

BOOL CSockListener::CreateAndBind(const sockaddr* pAddr)
{
    CSingleLockBS lock(&m_cs, TRUE);
    ms_nPendingAccepts = 0;
    return m_Listener.Open(NetEngine_Cast(g_pNetEngine)->m_IoContext, (const sockaddr_in*)pAddr);
}

BOOL CSockListener::ListenAndPostAccepts()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (!m_Listener.Listen(SOMAXCONN))
        return FALSE;
    ReplenishAccepts();
    return ms_nPendingAccepts > 0;
}

BOOL CSockListener::PostOneAccept()
{
    CSockStream* pSock = NetEngine_GetAcceptPool(g_pNetEngine)->Alloc();
    if (!pSock)
        return FALSE;
    pSock->m_pPool = NetEngine_GetAcceptPool(g_pNetEngine);
    if (pSock->StartAccept(m_Listener))
        return TRUE;
    pSock->CloseAndRelease();
    return FALSE;
}

// CSockListener_ReplenishAcceptsLocked
void CSockListener::ReplenishAccepts()
{
    int nTarget = NetEngine_GetAcceptCount(g_pNetEngine);
    if (nTarget < 10)
        nTarget = 10;
    while (ms_nPendingAccepts < nTarget && PostOneAccept())
        ++ms_nPendingAccepts;
}

void CSockListener::OnAccepted(CSockStream* pSock, bool bOk)
{
    {
        CSingleLockBS lock(&m_cs, TRUE);
        --ms_nPendingAccepts;
        if (!m_Listener.IsOpen())
            bOk = false;
        else
            ReplenishAccepts();
    }
    if (!bOk || !NetEngine_Cast(g_pNetEngine)->CreateNewSession(
                    pSock, NetEngine_GetAcceptSessionParam(g_pNetEngine)))
    {
        pSock->CloseAndRelease();
    }
}
