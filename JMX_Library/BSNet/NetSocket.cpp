// Asio needs Windows 7 or later. This source has compiler flags of its own (targets.py ASIO_DEFS) and
// no precompiled header.
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/ip/udp.hpp>
#include <asio/executor_work_guard.hpp>
#include <asio/post.hpp>

#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "BSNet/NetSocket.h"

using asio::ip::tcp;
using asio::ip::udp;

namespace
{

// The sockets know their executor's type: no type erased executor (the default) in every operation.
typedef asio::io_context::executor_type                             IoExecutor;
typedef asio::basic_stream_socket<tcp, IoExecutor>                  TcpSocket;
typedef asio::basic_socket_acceptor<tcp, IoExecutor>                TcpAcceptor;
typedef asio::basic_datagram_socket<udp, IoExecutor>                UdpSocket;

// Memory of one operation. A socket has at most one receive and one send, so Asio's record of the
// operation needs no allocation.
struct OP_MEMORY
{
    alignas(std::max_align_t) unsigned char aMemory[320];
    bool bUsed = false;
};

template <class T>
struct COpAllocator
{
    typedef T value_type;

    explicit COpAllocator(OP_MEMORY* p) : pMemory(p) {}
    template <class U> COpAllocator(const COpAllocator<U>& other) : pMemory(other.pMemory) {}

    T* allocate(size_t n)
    {
        if (!pMemory->bUsed && n * sizeof(T) <= sizeof(pMemory->aMemory))
        {
            pMemory->bUsed = true;
            return reinterpret_cast<T*>(pMemory->aMemory);
        }
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }

    void deallocate(T* p, size_t)
    {
        if (reinterpret_cast<unsigned char*>(p) == pMemory->aMemory)
            pMemory->bUsed = false;
        else
            ::operator delete(p);
    }

    template <class U> bool operator==(const COpAllocator<U>& other) const { return pMemory == other.pMemory; }
    template <class U> bool operator!=(const COpAllocator<U>& other) const { return pMemory != other.pMemory; }

    OP_MEMORY* pMemory;
};

template <>
struct COpAllocator<void>
{
    typedef void value_type;
    template <class U> struct rebind { typedef COpAllocator<U> other; };

    explicit COpAllocator(OP_MEMORY* p) : pMemory(p) {}
    template <class U> COpAllocator(const COpAllocator<U>& other) : pMemory(other.pMemory) {}
    template <class U> bool operator==(const COpAllocator<U>& other) const { return pMemory == other.pMemory; }
    template <class U> bool operator!=(const COpAllocator<U>& other) const { return pMemory != other.pMemory; }

    OP_MEMORY* pMemory;
};

struct COpHandler
{
    typedef COpAllocator<void> allocator_type;

    allocator_type get_allocator() const noexcept { return allocator_type(pMemory); }

    void operator()() const
    {
        pHandler->OnNetIo(nOp, nullptr, true, 0);
    }

    void operator()(const asio::error_code& ec, size_t nBytes) const
    {
        const bool bEnd = ec == asio::error::eof;
        pHandler->OnNetIo(nOp, nullptr, !ec || bEnd, bEnd ? 0 : (DWORD)nBytes);
    }

    INetIoHandler*  pHandler;
    int             nOp;
    OP_MEMORY*      pMemory;
};

tcp::endpoint ToTcp(const sockaddr_in* p)
{
    return tcp::endpoint(asio::ip::address_v4(ntohl(p->sin_addr.s_addr)), ntohs(p->sin_port));
}

udp::endpoint ToUdp(const sockaddr_in* p)
{
    return udp::endpoint(asio::ip::address_v4(ntohl(p->sin_addr.s_addr)), ntohs(p->sin_port));
}

template <class ENDPOINT>
void FromEndpoint(const ENDPOINT& ep, sockaddr_in* p)
{
    memset(p, 0, sizeof(*p));
    if (ep.address().is_v4())
    {
        p->sin_family = AF_INET;
        p->sin_port = htons(ep.port());
        p->sin_addr.s_addr = htonl(ep.address().to_v4().to_uint());
    }
}

int Concurrency()
{
    const unsigned n = std::thread::hardware_concurrency();
    return n > 2 ? (int)n : 2;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// CNetIoContext

struct TCP_OPS
{
    OP_MEMORY recv;
    OP_MEMORY send;
    OP_MEMORY post;
};

struct NET_IO_CONTEXT_IMPL
{
    ~NET_IO_CONTEXT_IMPL() {}

    // Memory of operations whose socket is gone: the context destroys their records.
    std::vector<std::unique_ptr<TCP_OPS>> orphans;
    std::mutex orphansLock;

    NET_IO_CONTEXT_IMPL() : io(Concurrency()), work(asio::make_work_guard(io)) {}

    asio::io_context io;
    asio::executor_work_guard<asio::io_context::executor_type> work;
};

CNetIoContext::CNetIoContext()
{
    m_pImpl = new NET_IO_CONTEXT_IMPL;
}

CNetIoContext::~CNetIoContext()
{
    delete m_pImpl;
}

void CNetIoContext::Run()
{
    m_pImpl->io.run();
}

void CNetIoContext::Stop()
{
    m_pImpl->io.stop();
}

// ---------------------------------------------------------------------------------------------
// CNetTcpSocket

struct NET_TCP_SOCKET_IMPL
{
    explicit NET_TCP_SOCKET_IMPL(NET_IO_CONTEXT_IMPL& ctx) : io(ctx), ops(new TCP_OPS), sock(ctx.io) {}

    ~NET_TCP_SOCKET_IMPL()
    {
        if (ops->recv.bUsed || ops->send.bUsed || ops->post.bUsed)
        {
            std::lock_guard<std::mutex> lock(io.orphansLock);
            io.orphans.push_back(std::move(ops));
        }
    }

    NET_IO_CONTEXT_IMPL&        io;
    std::unique_ptr<TCP_OPS>    ops;
    TcpSocket                   sock;
};

CNetTcpSocket::CNetTcpSocket()
{
    m_pImpl = NULL;
    m_lOpen = 0;
}

CNetTcpSocket::~CNetTcpSocket()
{
    delete m_pImpl;
}

bool CNetTcpSocket::Connect(CNetIoContext& io, const sockaddr_in* pBind, const sockaddr_in* pTo)
{
    if (!m_pImpl)
        m_pImpl = new NET_TCP_SOCKET_IMPL(*io.m_pImpl);
    asio::error_code ec;
    m_pImpl->sock.open(tcp::v4(), ec);
    if (!ec && pBind)
        m_pImpl->sock.bind(ToTcp(pBind), ec);
    if (!ec)
        m_pImpl->sock.connect(ToTcp(pTo), ec);
    if (ec)
    {
        asio::error_code ecClose;
        m_pImpl->sock.close(ecClose);
        WSASetLastError(ec.value());
        return false;
    }
    m_lOpen = 1;
    return true;
}

void CNetTcpSocket::ShutdownSend()
{
    if (!m_lOpen)
        return;
    asio::error_code ec;
    m_pImpl->sock.shutdown(asio::socket_base::shutdown_send, ec);
}

void CNetTcpSocket::Close(bool bAbort)
{
    if (!m_lOpen)
        return;
    m_lOpen = 0;
    asio::error_code ec;
    if (bAbort)
        m_pImpl->sock.set_option(asio::socket_base::linger(true, 0), ec);
    m_pImpl->sock.close(ec);
}

bool CNetTcpSocket::GetLocalAddr(sockaddr_in* pAddr) const
{
    memset(pAddr, 0, sizeof(*pAddr));
    if (!m_lOpen)
        return false;
    asio::error_code ec;
    const tcp::endpoint ep = m_pImpl->sock.local_endpoint(ec);
    if (ec)
        return false;
    FromEndpoint(ep, pAddr);
    return true;
}

bool CNetTcpSocket::AsyncRecv(void* pBuffer, DWORD dwSize, INetIoHandler* pHandler)
{
    if (!m_lOpen)
        return false;
    COpHandler handler = { pHandler, NET_IO_RECV, &m_pImpl->ops->recv };
    m_pImpl->sock.async_read_some(asio::buffer(pBuffer, dwSize), handler);
    return true;
}

bool CNetTcpSocket::AsyncSend(const void* pBuffer, DWORD dwSize, INetIoHandler* pHandler)
{
    if (!m_lOpen)
        return false;
    COpHandler handler = { pHandler, NET_IO_SEND, &m_pImpl->ops->send };
    m_pImpl->sock.async_write_some(asio::buffer(pBuffer, dwSize), handler);
    return true;
}

bool CNetTcpSocket::AsyncPost(INetIoHandler* pHandler)
{
    if (!m_lOpen)
        return false;
    COpHandler handler = { pHandler, NET_IO_POST, &m_pImpl->ops->post };
    asio::post(m_pImpl->io.io, handler);
    return true;
}

// ---------------------------------------------------------------------------------------------
// CNetTcpListener

struct NET_TCP_LISTENER_IMPL
{
    explicit NET_TCP_LISTENER_IMPL(NET_IO_CONTEXT_IMPL& ctx) : io(ctx), acceptor(ctx.io) {}

    NET_IO_CONTEXT_IMPL&    io;
    TcpAcceptor             acceptor;
};

CNetTcpListener::CNetTcpListener()
{
    m_pImpl = NULL;
    m_lOpen = 0;
}

CNetTcpListener::~CNetTcpListener()
{
    delete m_pImpl;
}

bool CNetTcpListener::Open(CNetIoContext& io, const sockaddr_in* pAddr)
{
    if (!m_pImpl)
        m_pImpl = new NET_TCP_LISTENER_IMPL(*io.m_pImpl);
    asio::error_code ec;
    m_pImpl->acceptor.open(tcp::v4(), ec);
    if (!ec)
        m_pImpl->acceptor.set_option(asio::socket_base::reuse_address(true), ec);
    if (!ec)
        m_pImpl->acceptor.bind(ToTcp(pAddr), ec);
    if (ec)
    {
        asio::error_code ecClose;
        m_pImpl->acceptor.close(ecClose);
        WSASetLastError(ec.value());
        return false;
    }
    m_lOpen = 1;
    return true;
}

bool CNetTcpListener::Listen(int nBacklog)
{
    if (!m_lOpen)
        return false;
    asio::error_code ec;
    m_pImpl->acceptor.listen(nBacklog, ec);
    return !ec;
}

void CNetTcpListener::Close()
{
    if (!m_lOpen)
        return;
    m_lOpen = 0;
    asio::error_code ec;
    m_pImpl->acceptor.close(ec);
}

bool CNetTcpListener::AsyncAccept(CNetTcpSocket& sock, sockaddr_in* pPeer, INetIoHandler* pHandler)
{
    if (!m_lOpen)
        return false;
    if (!sock.m_pImpl)
        sock.m_pImpl = new NET_TCP_SOCKET_IMPL(m_pImpl->io);
    CNetTcpSocket* pSock = &sock;
    m_pImpl->acceptor.async_accept(sock.m_pImpl->sock,
        [pSock, pPeer, pHandler](const asio::error_code& ec)
        {
            asio::error_code ecPeer;
            if (!ec)
            {
                FromEndpoint(pSock->m_pImpl->sock.remote_endpoint(ecPeer), pPeer);
                pSock->m_lOpen = 1;
            }
            pHandler->OnNetIo(NET_IO_ACCEPT, nullptr, !ec && !ecPeer, 0);
        });
    return true;
}

// ---------------------------------------------------------------------------------------------
// CNetUdpSocket

struct NET_UDP_SOCKET_IMPL
{
    explicit NET_UDP_SOCKET_IMPL(asio::io_context& io) : sock(io) {}

    UdpSocket       sock;
    udp::endpoint   from;
};

CNetUdpSocket::CNetUdpSocket()
{
    m_pImpl = NULL;
    m_lOpen = 0;
}

CNetUdpSocket::~CNetUdpSocket()
{
    delete m_pImpl;
}

bool CNetUdpSocket::Open(CNetIoContext& io, const sockaddr_in* pBind, bool bReuseAddress)
{
    if (!m_pImpl)
        m_pImpl = new NET_UDP_SOCKET_IMPL(io.m_pImpl->io);
    asio::error_code ec;
    m_pImpl->sock.open(udp::v4(), ec);
    if (!ec && bReuseAddress)
        m_pImpl->sock.set_option(asio::socket_base::reuse_address(true), ec);
    if (!ec)
        m_pImpl->sock.bind(ToUdp(pBind), ec);
    if (ec)
    {
        asio::error_code ecClose;
        m_pImpl->sock.close(ecClose);
        WSASetLastError(ec.value());
        return false;
    }
    m_lOpen = 1;
    return true;
}

void CNetUdpSocket::Close()
{
    if (!m_lOpen)
        return;
    m_lOpen = 0;
    asio::error_code ec;
    m_pImpl->sock.close(ec);
}

bool CNetUdpSocket::AsyncRecvFrom(void* pBuffer, DWORD dwSize, sockaddr_in* pFrom,
                                  INetIoHandler* pHandler)
{
    if (!m_lOpen)
        return false;
    NET_UDP_SOCKET_IMPL* pImpl = m_pImpl;
    pImpl->sock.async_receive_from(asio::buffer(pBuffer, dwSize), pImpl->from,
        [pImpl, pFrom, pHandler](const asio::error_code& ec, size_t nBytes)
        {
            if (!ec)
                FromEndpoint(pImpl->from, pFrom);
            pHandler->OnNetIo(NET_IO_RECV, nullptr, !ec, (DWORD)nBytes);
        });
    return true;
}

bool CNetUdpSocket::AsyncSendTo(const void* pBuffer, DWORD dwSize, const sockaddr_in* pTo,
                                INetIoHandler* pHandler, void* pContext)
{
    if (!m_lOpen)
        return false;
    m_pImpl->sock.async_send_to(asio::buffer(pBuffer, dwSize), ToUdp(pTo),
        [pHandler, pContext](const asio::error_code& ec, size_t nBytes)
        {
            pHandler->OnNetIo(NET_IO_SEND, pContext, !ec, (DWORD)nBytes);
        });
    return true;
}
