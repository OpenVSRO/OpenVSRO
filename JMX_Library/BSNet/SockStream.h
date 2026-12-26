#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/BaseSocket.h"
#include "BSLib/ChunkAllocator.h"
#include "BSNet/security/KeyExchange.h"
#include "BSNet/security/Security.h"

class CMsg;
class CSession;
class CTask;
class IFile;
struct IBSNet;

class CNetTcpListener;
class CSockStream;
template <class T> class CChunkAllocatorMT;

// Error codes returned by the socket functions; bit 0x8000 makes the proactor close the socket.
enum
{
    SOCK_ERR_FAILED             = 0x8002,   // socket invalid / Winsock error
    SOCK_ERR_NO_DATA            = 0x8003,   // completion with 0 bytes (peer closed)
    SOCK_ERR_TOO_MANY           = 0x8005,   // WSAEWOULDBLOCK / ERROR_NOT_ENOUGH_MEMORY / WSAENOBUFS
    SOCK_ERR_NO_TASK            = 0x8007,   // receive without a message task
    SOCK_ERR_CLOSED             = 0x8008,   // completion on a closed socket
    SOCK_ERR_NULL               = 0x8009,   // no socket / no session
    SOCK_ERR_INVALID_FILE       = 0x800A,
    SOCK_ERR_BAD_COUNT          = 0x800B,
    SOCK_ERR_BAD_CRC            = 0x800C,
    SOCK_ERR_BAD_SIZE           = 0x800D,
    SOCK_ERR_ACCEPT             = 0x800E,
    SOCK_ERR_NO_FILE            = 0x800F,
    SOCK_ERR_HANDSHAKE          = 0x8010,   // also: send before the handshake completed
    SOCK_ERR_NOT_SUPPORTED      = 0x8011,   // encrypted packet on a session without Blowfish
    SOCK_ERR_NO_HANDLER         = 0x8013,
    SOCK_ERR_PEER_NOT_RESPONDING = 0x8015,  // send queue over the configured limit

};

// Opcodes of the handshake.
enum
{
    SOCK_OP_FILE_DATA           = 0x1001,
    SOCK_OP_HANDSHAKE           = 0x5000,
    SOCK_OP_HANDSHAKE_ACCEPT    = 0x9000,
};

// TCP connection: framed CMsg packets, packet security and the handshake. The objects come from
// the engine's pools and are reused (CloseAndRelease).
//
// Receiving: complete packets (6-byte header, size & 0x7FFF payload, encrypted packets padded to 8
// bytes after the size word) are reassembled from the receive buffer into pooled CMsg objects and
// passed to the message callback (m_pfnOnMsg).
// Sending: a task's thread only queues the message (m_csSend); a thread of the engine copies what
// is queued into the 8 KB send buffer and sends it, one send at a time. Not in the original, which
// calls WSASend on the task's thread: that takes some 30 us for each message. Its send mode without a
// queue (dwSendMode 0) here only means that the length of the queue has no limit.
// Closing an accepted connection (Disconnect): the queued messages go out, then the peer sees the end
// of the connection; the session closes when the peer closed too. The original does it with
// TransmitFile(TF_DISCONNECT | TF_REUSE_SOCKET), which only Windows has.
class CSockStream : public CBaseSocket
{
public:
    typedef int (CSockStream::*PFN_MSG)(CMsg* pMsg);

    CSockStream();
    virtual ~CSockStream();                                                     // 0

    virtual void OnNetIo(int nOp, void* pContext, bool bOk, DWORD dwBytes);
    // Returns the queued messages, closes a connected socket (graceful or abortive) and resets
    // the object. 0x8009 for a NULL object.
    virtual int Close();

    // Clears the counters, the I/O blocks and the security state and returns the current
    // send/receive messages to the engine.
    void ResetState();

    // Close, then back to m_pPool as soon as no operation is pending.
    void CloseAndRelease();

    BOOL IsOpen() const { return m_Socket.IsOpen(); }
    sockaddr_in* GetLocalAddr(sockaddr_in* pAddr);

    // Client side: optional bind, connect, callbacks; stores the peer address.
    BOOL Connect(const sockaddr* pBindAddr, const sockaddr* pAddr);
    // Server side: waits for the next connection of the listener, which goes to
    // CSockListener::OnAccepted.
    BOOL StartAccept(CNetTcpListener& listener);
    // The first receive, once the socket has its session.
    BOOL StartReceive();

    // Ends the connection of a session. Returns 1 when that is under way (the session is closed when
    // it is done), 2/3 on an already closing / unbound socket, which reason 2 closes at once, 0 when
    // the socket is closed already.
    BYTE Disconnect(DWORD dwReason);

    // Under the socket lock: the ID of the owning session, 0 without one.
    DWORD GetOwnerSessionID();
    void SetTask(CTask* pTask);

    // Server side of the handshake: 0x5000 with the options, seeds and key exchange
    // parameters. TRUE when sent (and for client sockets, which do nothing).
    BOOL SendHandshakeRequest(SECURITY_HANDSHAKE_PARAM* pParam);
    // Sends through the installed send function once the handshake completed.
    int SendMsg(CMsg* pMsg);
    int SendFile(IFile* pFile, BOOL bSeek);

    // Obj::GetField_0x13C / SetField_0x13C / GetField_0x130 (AgentServer
    // 0x463880, 0x4841d0, 0x463890; unreferenced, kept by /OPT:NOREF).
    CSession* GetSession();
    void SetSession(CSession* pSession);
    DWORD GetCloseState();

    // message callbacks
    int OnMsgReceivedBeforeHandshake(CMsg* pMsg);
    int OnMsgReceivedAfterHandshake(CMsg* pMsg);

protected:
    int PrepareOutgoingMsg(CMsg** ppMsg);
    int EncodeOutgoingPacket(CMsg** ppMsg);
    int DecodeRecvPacket(WORD* pwSize);
    void SetupHandlers();
    int QueueMsg(CMsg* pMsg);
    int RequestSend();
    int FillSendBuffer();
    int SendNext();
    void StopSending();
    int PostRecv();
    int ProcessRecvData(DWORD dwBytes);
    int SendNextFileBlock(DWORD dwBytes);
    BOOL PeekSendQueue();
    void SetHandshaked();

public:
    CChunkAllocatorMT<CSockStream>* m_pPool;    // where CloseAndRelease puts it
    sockaddr_in         m_PeerAddr;
    // The queue and what QueueMsg looks at: written under m_cs and m_csSend, in this order.
    CCriticalSectionBS  m_csSend;
    CSockIoBuffer       m_SendBuf;              // under m_cs
    CSockIoBuffer       m_RecvBuf;
    DWORD               m_dwLastRecvTick;       // +12C GetTickCount of the last receive
    DWORD               m_dwCloseState;         // +130 disconnect reason, 6 = no more sends
    CMsg*               m_pSendMsg;             // +134 message being copied to the send block
    CMsg*               m_pRecvMsg;             // +138 message being reassembled
    CSession*           m_pSession;             // +13C
    CQue<CMsg*>         m_SendQueue;
    int                 m_nSendMsgOffset;       // +144
    int                 m_nRecvMsgOffset;       // +148
    BOOL                m_bSending;             // a send is requested or under way
    BOOL                m_bReceiving;           // a receive is under way
    BOOL                m_bDisconnecting;       // Disconnect
    CTask*              m_pTask;                // +150 receives the messages after the handshake
    BOOL                m_bHandshaked;          // +154
    SECURITY_STATE      m_Security;             // +158
    CKeySender          m_KeySender;            // +170 server role
    CKeyRepicient       m_KeyRecipient;         // +1B8 client role
    // Cleared by ResetState (the constructor calls it); never cleared in the original.
    BYTE                m_bHandshakeState;      // +0x200 SECURITY_HS_* (server role)
    PFN_MSG             m_pfnOnMsg;             // +22C
private:
    virtual void FreeToPool();
    CNetTcpSocket       m_Socket;               // under m_cs

public:
    // SessionSlot_GetElapsedTicks (0x46e6e0, Session.cpp): ticks since the last receive.
    DWORD GetIdleTicks();
    // Opcode 0x1001 on a session (0x470420, FileTransfer.cpp): the payload is written to the
    // file being received; the message is released. 0x8009 without a session, 0x800F without an
    // open file.
    int HandleFileTransferData(CMsg* pMsg);
};
