#include "SockPool.h"

#include "BSNet/NetEngine.h"
#include "BSNet/SockDatagram.h"
#include "BSNet/SockListener.h"
#include "BSNet/SockStream.h"

void CSockStream::FreeToPool()
{
    m_pPool->Free(this);
}

void CSockDatagram::FreeToPool()
{
    m_pPool->Free(this);
}

// Sock_Release_ConnectSockAddr, Sock_Release_Listener, Session_CloseSocketByType
void CSockStream::CloseAndRelease()
{
    Close();
    ReleaseWhenIdle();
}

// Sock_Release_Pool528
void CSockDatagram::CloseAndRelease()
{
    Close();
    ReleaseWhenIdle();
}
