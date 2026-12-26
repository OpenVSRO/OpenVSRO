#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/BaseSocket.h"

class CMsg;
class CTask;

template <class T> class CChunkAllocatorMT;

// UDP socket of the engine. A datagram holds whole messages, framed like the packets of a stream (no
// security).
class CSockDatagram : public CBaseSocket
{
public:
    CSockDatagram();
    virtual ~CSockDatagram();

    virtual void OnNetIo(int nOp, void* pContext, bool bOk, DWORD dwBytes);
    virtual int Close();
    // Close, then back to m_pPool as soon as no operation is pending.
    void CloseAndRelease();

    // CSockDatagram_OpenAndBind: UDP socket bound to INADDR_ANY:wPort (SO_REUSEADDR for a
    // non-zero port).
    BOOL Open(WORD wPort);
    void SetTask(CTask* pTask);
    BOOL StartReceive();

    // Session_InvokeCallback248: sends the message. The socket owns the message afterwards
    // (released when the send completed or failed).
    int Send(const sockaddr* pTo, CMsg* pMsg);

private:
    virtual void FreeToPool();
    int PostRecvFrom();
    void DispatchDatagram(DWORD dwBytes);

public:
    CChunkAllocatorMT<CSockDatagram>* m_pPool;

private:
    CNetUdpSocket       m_Socket;           // under m_cs, as everything here
    CTask*              m_pTask;            // receives the datagrams
    sockaddr_in         m_FromAddr;         // the sender of the datagram in m_aRecv
    BYTE                m_aRecv[SOCK_IO_BUFFER_SIZE];
};

// NETENGINE_DATAGRAM::CreateDatagramSocket / SendDatagram (NetEngine.h) are defined here
// (SockDatagram.cpp).
