#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/thread/SynchObject.h"
#include "BSNet/NetSocket.h"

class CSockStream;

// Listening socket. It keeps a number of accepts pending, each on a pooled CSockStream.
class CSockListener
{
public:
    CSockListener();
    ~CSockListener();

    // TCP socket, SO_REUSEADDR, bind. Resets the pending accept count.
    BOOL CreateAndBind(const sockaddr* pAddr);
    // listen, then the initial accepts.
    BOOL ListenAndPostAccepts();
    void Close();

    // An accept ended: starts the next one and gives the connection a session; on failure the socket
    // goes back to its pool.
    void OnAccepted(CSockStream* pSock, bool bOk);

private:
    // Takes one socket from the accept pool and starts an accept on it. TRUE when started.
    BOOL PostOneAccept();
    // As many accepts as needed to keep the configured number pending.
    void ReplenishAccepts();

private:
    CNetTcpListener         m_Listener;     // under m_cs
    CCriticalSectionBS      m_cs;

public:
    // Number of accepts pending (0x4F9D0C); under m_cs.
    static int ms_nPendingAccepts;
};
