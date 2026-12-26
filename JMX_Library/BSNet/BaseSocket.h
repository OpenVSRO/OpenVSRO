#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string.h>

#include "BSLib/thread/SynchObject.h"
#include "BSNet/NetSocket.h"

// Size of the receive and the send buffer of a socket.
enum { SOCK_IO_BUFFER_SIZE = 0x2000 };

// A receive buffer is filled from nUsed on and consumed from nRead; the send buffer is filled from
// the front and drained after each completed send.
struct CSockIoBuffer
{
    BYTE    aData[SOCK_IO_BUFFER_SIZE];
    int     nUsed;
    int     nRead;

    CSockIoBuffer()
    {
        Reset();
    }

    void Reset()
    {
        nUsed = 0;
        nRead = 0;
    }

    int GetUnread() const
    {
        return nUsed - nRead;
    }

    // Moves the unread bytes to the front, to make room for the next receive.
    void Compact()
    {
        const int nRest = GetUnread();
        if (nRest && nRead)
            memmove(aData, aData + nRead, nRest);
        nUsed = nRest;
        nRead = 0;
    }

    // Drops the first nBytes, which were sent.
    void DropFront(int nBytes)
    {
        const int nRest = nUsed - nBytes;
        if (nRest > 0)
            memmove(aData, aData + nBytes, nRest);
        nUsed = nRest > 0 ? nRest : 0;
    }
};

// Kind of a socket object (+0x4C).
enum
{
    SOCK_KIND_NONE      = -1,
    SOCK_KIND_STREAM    = 0,
    SOCK_KIND_DATAGRAM  = 1,
    SOCK_KIND_LISTENER  = 2,
};

// Role of a stream socket (+0x8).
enum
{
    SOCK_ROLE_NONE      = -1,
    SOCK_ROLE_ACCEPTED  = 0,    // server side, from the listener
    SOCK_ROLE_CONNECTED = 1,    // client side, created by connect
};

// Base of the pooled sockets. A socket goes back to its pool when no operation of it is pending any
// more: until then the system may write into its buffers. Not in the original (fix): there a socket
// could be handed out again while its cancelled receive was still queued, which then closed the new
// connection.
class CBaseSocket : public INetIoHandler
{
public:
    CBaseSocket();
    virtual ~CBaseSocket();                                         // 0

    // Closes the socket; returns 0.
    virtual int Close() = 0;

    // Obj::GetField_0x4C (AgentServer 0x463840; unreferenced, kept by /OPT:NOREF)
    int GetKind();

protected:
    // One more / one less pending operation. EndIo is the last thing a handler does with the
    // socket: it may be in the pool afterwards. The owner of the socket counts as one, too:
    // ReleaseWhenIdle calls FreeToPool now or at the last EndIo.
    void BeginIo();
    void EndIo();
    void ReleaseWhenIdle();
    virtual void FreeToPool() = 0;

public:
    int                 m_nRole;        // SOCK_ROLE_*
    BOOL                m_bGraceful;    // stream close: no more data goes out, instead of a reset
    CCriticalSectionBS  m_cs;
    int                 m_nKind;        // SOCK_KIND_*

private:
    volatile LONG       m_nPendingIo;
};
