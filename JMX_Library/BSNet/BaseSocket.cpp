#include "BaseSocket.h"

CBaseSocket::CBaseSocket()
{
    m_nKind = SOCK_KIND_NONE;
    m_bGraceful = FALSE;
    m_nRole = SOCK_ROLE_NONE;
    m_nPendingIo = 1;
}

CBaseSocket::~CBaseSocket()
{
}

// nullsub_991
int CBaseSocket::GetKind()
{
    return m_nKind;
}

void CBaseSocket::BeginIo()
{
    InterlockedIncrement(&m_nPendingIo);
}

void CBaseSocket::EndIo()
{
    if (InterlockedDecrement(&m_nPendingIo))
        return;
    m_nPendingIo = 1;       // the next owner
    FreeToPool();
}

void CBaseSocket::ReleaseWhenIdle()
{
    EndIo();
}
