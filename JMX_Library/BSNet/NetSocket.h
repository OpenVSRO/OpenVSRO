#pragma once

#include <winsock2.h>
#include <windows.h>

// The sockets of the network engine over Asio (ThirdParty\asio-1.40.0): completion ports on Windows,
// epoll on Linux. Not in the original, which calls Winsock directly. NetSocket.cpp is the only source
// that includes Asio, its headers are too expensive for the ones that include this file.
//
// A socket is not locked in here: its owner makes the calls for one socket one after the other. The
// handler of an operation runs on a thread in CNetIoContext::Run, never inside the call that started
// the operation, and it runs for every operation that was started, also after Close.

enum
{
    NET_IO_ACCEPT   = 0,
    NET_IO_RECV     = 1,
    NET_IO_SEND     = 2,
    NET_IO_POST     = 3,
};

class INetIoHandler
{
public:
    // An operation ended. pContext is the one it was started with. bOk with 0 bytes: the peer closed
    // the connection.
    virtual void OnNetIo(int nOp, void* pContext, bool bOk, DWORD dwBytes) = 0;

protected:
    ~INetIoHandler() {}
};

struct NET_IO_CONTEXT_IMPL;
struct NET_TCP_SOCKET_IMPL;
struct NET_TCP_LISTENER_IMPL;
struct NET_UDP_SOCKET_IMPL;

// Runs the handlers. It has to outlive its sockets.
class CNetIoContext
{
public:
    CNetIoContext();
    ~CNetIoContext();

    // Runs handlers on the calling thread until Stop.
    void Run();
    // Every Run returns; the handlers that did not run yet are dropped with the context.
    void Stop();

public:
    NET_IO_CONTEXT_IMPL* m_pImpl;

private:
    CNetIoContext(const CNetIoContext&);
    CNetIoContext& operator=(const CNetIoContext&);
};

class CNetTcpSocket
{
public:
    CNetTcpSocket();
    ~CNetTcpSocket();

    // Creates the socket, binds it (pBind may be NULL) and waits for the connection.
    bool Connect(CNetIoContext& io, const sockaddr_in* pBind, const sockaddr_in* pTo);
    bool IsOpen() const { return m_lOpen != 0; }
    // No more data goes out; the peer sees the end of the connection after the data already sent.
    void ShutdownSend();
    // bAbort: resets the connection instead of ending it.
    void Close(bool bAbort);
    bool GetLocalAddr(sockaddr_in* pAddr) const;

    // One receive and one send at a time. The buffer must stay until the handler ran. False, and no
    // handler, when the socket is closed.
    bool AsyncRecv(void* pBuffer, DWORD dwSize, INetIoHandler* pHandler);
    bool AsyncSend(const void* pBuffer, DWORD dwSize, INetIoHandler* pHandler);
    // Runs the handler on a thread of the context, with NET_IO_POST. One at a time; any thread may
    // call it without the owner's lock.
    bool AsyncPost(INetIoHandler* pHandler);

private:
    friend class CNetTcpListener;
    NET_TCP_SOCKET_IMPL*    m_pImpl;
    volatile LONG           m_lOpen;    // read by other threads

    CNetTcpSocket(const CNetTcpSocket&);
    CNetTcpSocket& operator=(const CNetTcpSocket&);
};

class CNetTcpListener
{
public:
    CNetTcpListener();
    ~CNetTcpListener();

    bool Open(CNetIoContext& io, const sockaddr_in* pAddr);
    bool Listen(int nBacklog);
    bool IsOpen() const { return m_lOpen != 0; }
    void Close();
    // Accepts the next connection into sock, which is closed, and stores the address of the peer.
    // Several accepts may wait. The handler gets NET_IO_ACCEPT.
    bool AsyncAccept(CNetTcpSocket& sock, sockaddr_in* pPeer, INetIoHandler* pHandler);

private:
    NET_TCP_LISTENER_IMPL*  m_pImpl;
    volatile LONG           m_lOpen;

    CNetTcpListener(const CNetTcpListener&);
    CNetTcpListener& operator=(const CNetTcpListener&);
};

class CNetUdpSocket
{
public:
    CNetUdpSocket();
    ~CNetUdpSocket();

    bool Open(CNetIoContext& io, const sockaddr_in* pBind, bool bReuseAddress);
    bool IsOpen() const { return m_lOpen != 0; }
    void Close();
    // One receive at a time; pFrom is written before the handler runs.
    bool AsyncRecvFrom(void* pBuffer, DWORD dwSize, sockaddr_in* pFrom, INetIoHandler* pHandler);
    // Any number of sends at a time.
    bool AsyncSendTo(const void* pBuffer, DWORD dwSize, const sockaddr_in* pTo,
                     INetIoHandler* pHandler, void* pContext);

private:
    NET_UDP_SOCKET_IMPL*    m_pImpl;
    volatile LONG           m_lOpen;

    CNetUdpSocket(const CNetUdpSocket&);
    CNetUdpSocket& operator=(const CNetUdpSocket&);
};
