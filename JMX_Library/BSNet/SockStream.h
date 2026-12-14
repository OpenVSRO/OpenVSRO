#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/BaseSocket.h"
#include "BSNet/QueMT.h"
#include "BSNet/security/KeyExchange.h"
#include "BSNet/security/Security.h"

class CMsg;
class CSession;
class CTask;
class IFile;
struct IBSNet;

// The callback slots hold plain code pointers in the original.
class __single_inheritance CSockStream;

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

    SOCK_SEND_NOT_PENDING       = 0x12,     // send completion without an outstanding send
    SOCK_SEND_BUFFER_EMPTY      = 6,        // PostWSASend on an empty send buffer
};

// Opcodes of the handshake.
enum
{
    SOCK_OP_FILE_DATA           = 0x1001,
    SOCK_OP_HANDSHAKE           = 0x5000,
    SOCK_OP_HANDSHAKE_ACCEPT    = 0x9000,
};

// TCP connection: framed CMsg packets, packet security and the handshake. The objects come from
// the engine's pools and are reused (CloseAndDrainQueue / ResetState).
//
// Receiving: WSARecv into the receive block; complete packets (6-byte header, size & 0x7FFF
// payload, encrypted packets padded to 8 bytes after the size word) are reassembled into pooled
// CMsg objects and passed to the message callback (+0x22C).
// Sending (send mode from the engine's per-role config): mode 0 issues one WSASend per CMsg;
// mode 1 queues the messages and copies them into the 8 KB send block, one WSASend at a time.
class CSockStream : public CBaseSocket
{
public:
    typedef int (CSockStream::*PFN_IO)(LPOVERLAPPED pOverlapped, DWORD dwBytes);
    typedef int (CSockStream::*PFN_MSG)(CMsg* pMsg);

    CSockStream();
    virtual ~CSockStream();                                                     // 0

    // AssociateHandle with the proactor, then the first WSARecv.
    virtual BOOL AttachToProactor(CServiceObjectSock* pProactor, HANDLE hHandle); // 1
    // Dispatches to the completion callback 2 * type + dw18 of the block.
    virtual int OnIOCompletion(DWORD dwBytes, LPOVERLAPPED pOverlapped);         // 2
    // Returns the queued messages, closes a connected socket (graceful or abortive) and resets
    // the object. 0x8009 for a NULL object.
    virtual int Close();                                                        // 4

    // Clears the counters, the I/O blocks and the security state and returns the current
    // send/receive messages to the engine.
    void ResetState();

    // Sock_Release_ConnectSockAddr / Sock_Release_Listener (SockPool.cpp): Close, then back to
    // the engine's connect / accept pool. The original takes the socket as a parameter and does
    // nothing for NULL; the callers test it.
    void ReleaseToConnectPool(IBSNet* pEngine);
    void ReleaseToAcceptPool(IBSNet* pEngine);
    // Session_CloseSocketByType (SockPool.cpp): Close; an accepted socket gets a new AcceptEx on
    // the listener (back to the accept pool when that fails), a connecting socket goes back to
    // the connect pool. The original does nothing for NULL; the caller (CSession) tests it.
    void CloseAndRelease(IBSNet* pEngine);

    // Client side: optional bind, connect, events, callbacks; stores the peer address.
    BOOL Connect(const sockaddr* pBindAddr, const sockaddr* pAddr);
    // Server side: new socket, AcceptEx on hListen (completion port model) or events.
    BOOL PrepareAccept(SOCKET hListen);
    // Takes the accepted connection from hListen (accept() or the AcceptEx result) and stores
    // the peer address. 0 on success.
    int AcceptPeer(SOCKET hListen);
    // getsockopt(SO_CONNECT_TIME).
    BOOL GetConnectTime(DWORD* pdwSeconds);
    BOOL CreateEvents();
    void SetupHandlersAndQueue();

    // TransmitFile(TF_DISCONNECT | TF_REUSE_SOCKET) on the disconnect block. Returns 1 when
    // the disconnect was issued, 2/3 when the socket was closed instead (dwReason 2 on an
    // unbound or already closing socket), 0 on synchronous failure.
    BYTE DisconnectReuse(DWORD dwReason);

    // Under the socket lock: the ID of the owning session, 0 without one.
    DWORD GetOwnerSessionID();
    void SetTask(CTask* pTask);
    void ClearCloseStateLocked();

    // Server side of the handshake: 0x5000 with the options, seeds and key exchange
    // parameters. TRUE when sent (and for client sockets, which do nothing).
    BOOL SendHandshakeRequest(SECURITY_HANDSHAKE_PARAM* pParam);
    // Sends through the installed send function once the handshake completed.
    int SendMsg(CMsg* pMsg);
    int SendFile(IFile* pFile, BOOL bSeek);

    // Obj::GetField_0x13C / SetField_0x13C / GetField_0x130 / GetField_0x14C (AgentServer
    // 0x463880, 0x4841d0, 0x463890, 0x484290; unreferenced, kept by /OPT:NOREF).
    CSession* GetSession();
    void SetSession(CSession* pSession);
    DWORD GetCloseState();
    LONG GetPendingSends();

    // send functions (+0x230)
    int SendQueued(CMsg* pMsg);
    int SendQueuedWithLimit(CMsg* pMsg);

    // completion callbacks (+0x204)
    int OnMsgSent(LPOVERLAPPED pOverlapped, DWORD dwBytes);
    int FillSendBuffer(LPOVERLAPPED pOverlapped, DWORD dwBytes);
    int OnFileSent(LPOVERLAPPED pOverlapped, DWORD dwBytes);
    int SendNextFileBlock(DWORD dwBytes);
    int ProcessRecvData(LPOVERLAPPED pOverlapped, DWORD dwBytes);

    // message callbacks (+0x22C)
    int OnMsgReceivedBeforeHandshake(CMsg* pMsg);
    int OnMsgReceivedAfterHandshake(CMsg* pMsg);

protected:
    int PrepareOutgoingMsg(CMsg** ppMsg);
    int EncodeOutgoingPacket(CMsg** ppMsg);
    int DecodeRecvPacket(WORD* pwSize);
    int PostWSASend(SOCK_OVERLAPPED* pOverlapped);
    int PostRecv();
    BOOL PeekSendQueue();
    void SetHandshaked();

public:
    sockaddr_in         m_PeerAddr;             // +50
    CSockIoBlock        m_ovSend;               // +60  SOCK_IO_SEND
    CSockIoBlock        m_ovRecv;               // +A4  SOCK_IO_RECV
    CSockIoBlock        m_ovDisconnect;         // +E8  SOCK_IO_DISCONNECT (TransmitFile)
    DWORD               m_dwLastRecvTick;       // +12C GetTickCount of the last receive
    DWORD               m_dwCloseState;         // +130 disconnect reason, 6 = no more sends
    CMsg*               m_pSendMsg;             // +134 message being copied to the send block
    CMsg*               m_pRecvMsg;             // +138 message being reassembled
    CSession*           m_pSession;             // +13C
    IQue<CMsg*>*         m_pSendQueue;           // +140 send mode 1
    int                 m_nSendMsgOffset;       // +144
    int                 m_nRecvMsgOffset;       // +148
    volatile LONG       m_nPendingSends;        // +14C
    CTask*              m_pTask;                // +150 receives the messages after the handshake
    BOOL                m_bHandshaked;          // +154
    SECURITY_STATE      m_Security;             // +158
    CKeySender          m_KeySender;            // +170 server role
    CKeyRepicient       m_KeyRecipient;         // +1B8 client role
    // Cleared by ResetState (the constructor calls it); never cleared in the original.
    BYTE                m_bHandshakeState;      // +0x200 SECURITY_HS_* (server role)
    PFN_IO              m_apfnIo[10];           // +204 indexed by 2 * type + dw18
    PFN_MSG             m_pfnOnMsg;             // +22C
    PFN_MSG             m_pfnSend;              // +230
public:
    // SessionSlot_GetElapsedTicks (0x46e6e0, Session.cpp): ticks since the last receive.
    DWORD GetIdleTicks();
    // Opcode 0x1001 on a session (0x470420, FileTransfer.cpp): the payload is written to the
    // file being received; the message is released. 0x8009 without a session, 0x800F without an
    // open file.
    int HandleFileTransferData(CMsg* pMsg);
};

C_ASSERT(sizeof(CSockStream::PFN_IO) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(FIELD_OFFSET(CSockStream, m_PeerAddr) == (sizeof(void*) == 8 ? 120 : 0x50));
C_ASSERT(FIELD_OFFSET(CSockStream, m_ovSend) == (sizeof(void*) == 8 ? 136 : 0x60));
C_ASSERT(FIELD_OFFSET(CSockStream, m_ovRecv) == (sizeof(void*) == 8 ? 240 : 0xA4));
C_ASSERT(FIELD_OFFSET(CSockStream, m_ovDisconnect) == (sizeof(void*) == 8 ? 344 : 0xE8));
C_ASSERT(FIELD_OFFSET(CSockStream, m_dwLastRecvTick) == (sizeof(void*) == 8 ? 448 : 0x12C));
C_ASSERT(FIELD_OFFSET(CSockStream, m_pSession) == (sizeof(void*) == 8 ? 472 : 0x13C));
C_ASSERT(FIELD_OFFSET(CSockStream, m_nPendingSends) == (sizeof(void*) == 8 ? 496 : 0x14C));
C_ASSERT(FIELD_OFFSET(CSockStream, m_pTask) == (sizeof(void*) == 8 ? 504 : 0x150));
C_ASSERT(FIELD_OFFSET(CSockStream, m_Security) == (sizeof(void*) == 8 ? 520 : 0x158));
C_ASSERT(FIELD_OFFSET(CSockStream, m_KeySender) == (sizeof(void*) == 8 ? 560 : 0x170));
C_ASSERT(FIELD_OFFSET(CSockStream, m_KeyRecipient) == (sizeof(void*) == 8 ? 656 : 0x1B8));
C_ASSERT(FIELD_OFFSET(CSockStream, m_bHandshakeState) == (sizeof(void*) == 8 ? 752 : 0x200));
C_ASSERT(FIELD_OFFSET(CSockStream, m_apfnIo) == (sizeof(void*) == 8 ? 760 : 0x204));
C_ASSERT(FIELD_OFFSET(CSockStream, m_pfnOnMsg) == (sizeof(void*) == 8 ? 840 : 0x22C));
C_ASSERT(FIELD_OFFSET(CSockStream, m_pfnSend) == (sizeof(void*) == 8 ? 848 : 0x230));
C_ASSERT(sizeof(CSockStream) == (sizeof(void*) == 8 ? 856 : 0x234));
