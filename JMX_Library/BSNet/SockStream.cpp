#include "SockStream.h"

#include <string.h>

#include "BSLib/file/IFile.h"
#include "BSLib/thread/Task.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngine.h"
#include "BSNet/NetEngineLog.h"
#include "BSNet/SockListener.h"

namespace
{

// Clears the read position and hands a message back to the engine.
inline void ReleaseMsgToEngine(CMsg* pMsg)
{
    pMsg->m_wReadPos = pMsg->m_wWritePos;
    g_pNetEngine->ReleaseMsg(pMsg);
}

// Size of a packet on the wire: header + payload, encrypted packets padded to 8 bytes after
// the size word.
inline int WireSizeEncrypted(WORD wSizeField)
{
    return CBlowFish::AlignUp8((WORD)((wSizeField & MSG_SIZE_MASK) + MSG_HEADER_SIZE) - 2) + 2;
}

inline int WireSizePlain(WORD wSizeField)
{
    return (WORD)((wSizeField & MSG_SIZE_MASK) + MSG_HEADER_SIZE);
}

// Count and CRC bytes of a handshake packet the client sends.
inline void SignPacket(CMsg* pMsg, SECURITY_STATE* pSecurity)
{
    pMsg->SetCountByte(Security_NextCountByte(pSecurity));
    WORD wLen = (WORD)(pMsg->GetPayloadSize() + MSG_HEADER_SIZE);
    const BYTE* pData = pMsg->PtrAt(0);
    pMsg->SetCrcByte(Security_ComputeCrcByte(pData, &pSecurity->Crc, wLen));
}

} // namespace

CSockStream::CSockStream()
{
    m_pPool = NULL;
    // SocketHandle_Init: CRC seed 0, running value -1.
    m_Security.Crc.dwSeed = 0;
    m_Security.Crc.dwValue = 0xFFFFFFFF;
    m_Security.bCountAdd = 0;
    m_Security.bCountMul = 0;
    m_pSendMsg = NULL;
    m_pRecvMsg = NULL;
    m_pSession = NULL;
    m_bSending = FALSE;
    m_bReceiving = FALSE;
    ResetState();
    m_pfnOnMsg = NULL;
    m_nKind = SOCK_KIND_STREAM;
}

CSession* CSockStream::GetSession()
{
    return m_pSession;
}

DWORD CSockStream::GetCloseState()
{
    return m_dwCloseState;
}

CSockStream::~CSockStream()
{
    Close();
}

void CSockStream::ResetState()
{
    CSingleLockBS lock(&m_cs, TRUE);
    CSingleLockBS lockSend(&m_csSend, TRUE);
    m_nSendMsgOffset = 0;
    m_nRecvMsgOffset = 0;
    m_SendBuf.Reset();
    m_RecvBuf.Reset();
    m_pTask = NULL;
    m_pSession = NULL;
    m_dwLastRecvTick = 0;
    m_dwCloseState = 0;
    m_bDisconnecting = FALSE;
    m_bHandshaked = FALSE;
    m_bHandshakeState = 0;
    m_Security.bOptions = 0;
    m_Security.bCountAdd = 0;
    m_Security.bCountMul = 0;
    m_Security.Crc.dwSeed = 0;
    m_Security.Crc.dwValue = 0xFFFFFFFF;
    memset(&m_PeerAddr, 0, sizeof(m_PeerAddr));
    if (m_pSendMsg)
    {
        ReleaseMsgToEngine(m_pSendMsg);
        m_pSendMsg = NULL;
    }
    if (m_pRecvMsg)
    {
        ReleaseMsgToEngine(m_pRecvMsg);
        m_pRecvMsg = NULL;
    }
}

BYTE CSockStream::Disconnect(DWORD dwReason)
{
    CSingleLockBS lock(&m_cs, TRUE);
    BYTE bResult = 0;
    if (!m_pSession)
        bResult = 3;
    if (m_bDisconnecting)
        bResult = 2;
    if (bResult && dwReason == 2)
    {
        m_Socket.Close(false);
        return bResult;
    }

    // A disconnect already in progress keeps its reason.
    if (bResult == 2)
        return bResult;
    if (!m_Socket.IsOpen())
        return 0;

    CSingleLockBS lockSend(&m_csSend, TRUE);
    m_dwCloseState = dwReason;
    m_bDisconnecting = TRUE;
    if (!m_bSending)
        m_Socket.ShutdownSend();
    // The receive sees the end of the connection. It is not under way when it asked for this.
    if (!m_bReceiving)
        PostRecv();
    return 1;
}

int CSockStream::Close()
{
    CSingleLockBS lock(&m_cs, TRUE);
    CSingleLockBS lockSend(&m_csSend, TRUE);
    CMsg* pMsg = NULL;
    while (m_SendQueue.Pop(pMsg))
    {
        if (g_pNetEngine)
            g_pNetEngine->ReleaseMsg(pMsg);
    }

    // The original keeps the handle of an accepted socket for the next AcceptEx.
    if (m_nRole == SOCK_ROLE_CONNECTED && !m_bGraceful)
        m_Socket.Close(true);
    else
    {
        m_Socket.ShutdownSend();
        m_Socket.Close(false);
    }
    m_nRole = SOCK_ROLE_NONE;

    if (!g_bNetEngineShutdown)
        ResetState();
    return 0;
}

void CSockStream::SetupHandlers()
{
    m_pfnOnMsg = &CSockStream::OnMsgReceivedBeforeHandshake;
    m_dwLastRecvTick = GetTickCount();
}

DWORD CSockStream::GetOwnerSessionID()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (!m_pSession)
        return 0;
    return m_pSession->m_dwID;
}

BOOL CSockStream::Connect(const sockaddr* pBindAddr, const sockaddr* pAddr)
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (!m_Socket.Connect(NetEngine_Cast(g_pNetEngine)->m_IoContext, (const sockaddr_in*)pBindAddr,
                          (const sockaddr_in*)pAddr))
    {
        return FALSE;
    }
    m_nRole = SOCK_ROLE_CONNECTED;
    SetupHandlers();
    m_PeerAddr = *(const sockaddr_in*)pAddr;
    return TRUE;
}

BOOL CSockStream::StartAccept(CNetTcpListener& listener)
{
    m_nRole = SOCK_ROLE_ACCEPTED;
    BeginIo();
    if (listener.AsyncAccept(m_Socket, &m_PeerAddr, this))
        return TRUE;
    EndIo();
    return FALSE;
}

BOOL CSockStream::StartReceive()
{
    return PostRecv() == 0;
}

sockaddr_in* CSockStream::GetLocalAddr(sockaddr_in* pAddr)
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_Socket.GetLocalAddr(pAddr);
    return pAddr;
}

BOOL CSockStream::SendHandshakeRequest(SECURITY_HANDSHAKE_PARAM* pParam)
{
    CSingleLockBS lock(&m_cs, TRUE);
    CSingleLockBS lockSend(&m_csSend, TRUE);
    if (m_nRole == SOCK_ROLE_CONNECTED)
        return TRUE;

    Security_ApplyHandshakeFlags(&m_Security, pParam);
    if (NetEngine_GetSecurityMode(g_pNetEngine) & SECURITY_MODE_KEY_EXCHANGE)
        pParam->bOptions |= SECURITY_OPT_KEY_EXCHANGE;

    CMsg* pMsg = g_pNetEngine->AllocMsg(FALSE);
    if (!pMsg)
        return FALSE;
    pMsg->SetOpcode(SOCK_OP_HANDSHAKE);
    pMsg->WriteBytes(&pParam->bOptions, 1);
    if (pParam->bOptions & SECURITY_OPT_BLOWFISH)
        pMsg->WriteBytes(pParam->BlowFishKey, 8);
    if (pParam->bOptions & SECURITY_OPT_COUNT_CRC)
    {
        pMsg->WriteBytes(&pParam->dwCountSeed, 4);
        pMsg->WriteBytes(&pParam->dwCrcSeed, 4);
    }

    m_bHandshakeState = SECURITY_HS_BLOWFISH | SECURITY_HS_COUNT_CRC;
    if (NetEngine_GetSecurityMode(g_pNetEngine) & SECURITY_MODE_KEY_EXCHANGE)
    {
        KEYEXCHANGE_SERVER_PARAM param;
        m_KeySender.GenerateServerParams(&param);
        pMsg->WriteBytes(&param, sizeof(param));
        m_bHandshakeState |= SECURITY_HS_KEY_EXCHANGE;
    }

    int nResult = QueueMsg(pMsg);
    ReleaseMsgToEngine(pMsg);
    if (nResult)
        return FALSE;
    return TRUE;
}

// Applies count/CRC and Blowfish to a message about to be sent. Encryption writes the packet
// into a new pooled message that replaces *ppMsg (returns 1); the caller keeps its reference to
// the original.
int CSockStream::EncodeOutgoingPacket(CMsg** ppMsg)
{
    if (m_pSession->m_bTrusted == 1)
        return 0;

    CMsg* pMsg = *ppMsg;
    WORD wLen = (WORD)((*pMsg->m_pSize & MSG_SIZE_MASK) + MSG_HEADER_SIZE);
    int nResult = 0;
    BYTE* pData = pMsg->PtrAt(0);

    if (m_Security.bOptions & SECURITY_OPT_COUNT_CRC)
    {
        if (m_nRole == SOCK_ROLE_CONNECTED)
        {
            BYTE bCount = Security_NextCountByte(&m_Security);
            *(*ppMsg)->m_pCount = bCount;
            *(*ppMsg)->m_pCrc = 0;
            *(*ppMsg)->m_pCrc = Security_ComputeCrcByte(pData, &m_Security.Crc, wLen);
        }
        else
        {
            *(*ppMsg)->m_pCount = 0;
            *(*ppMsg)->m_pCrc = 0;
        }
    }

    BYTE bBlowFish = m_Security.bOptions & SECURITY_OPT_BLOWFISH;
    if (bBlowFish && (*(*ppMsg)->m_pSize & MSG_ENCRYPTED))
    {
        WORD wPlain = (WORD)((*(*ppMsg)->m_pSize & MSG_SIZE_MASK) + 4);
        WORD wPadded = (WORD)CBlowFish::AlignUp8(wPlain);
        if (wPadded + 2 > 0x1000)
        {
            // "How did this happen? How big is this message that encryption fails? Don't
            // encrypt things like this!"
            NetEngineLog(0x1000000,
                         "\xBE\xEE\xB6\xBB\xB0\xD4 \xB5\xC8\xB0\xC5\xB3\xC4? \xB5\xB5\xB4\xEB"
                         "\xC3\xBC \xBE\xF3\xB8\xB6\xB3\xAA \xC5\xAB \xB8\xDE\xBD\xC3\xC1\xF6"
                         "\xC0\xCC\xB1\xE6\xB7\xA1 encryption fail\xC0\xCC \xB3\xAA\xB4\xC2"
                         "\xB0\xC5\xB3\xC4? \xC0\xCC\xB7\xB1\xB0\xC7 \xBE\xCF\xC8\xA3\xC8\xAD "
                         "\xC7\xCF\xC1\xF6 \xB8\xBB\xB6\xF5\xB8\xBB\xBE\xDF! [msgid: 0x%x]",
                         (*ppMsg)->GetOpcode());
            (*ppMsg)->ClearEncryptFlag();
            return nResult;
        }

        CMsg* pEncrypted = g_pNetEngine->AllocMsg(TRUE);
        if (!pEncrypted)
            return SOCK_ERR_TOO_MANY;
        BYTE* pDst = pEncrypted->PtrAt(2);
        BYTE* pSrc = (*ppMsg)->PtrAt(2);
        m_Security.BlowFish.Encrypt(pSrc, pDst, wPlain);
        pEncrypted->SetPayloadSize((WORD)(wPlain - 4));

        WORD wTotal = (WORD)(wPadded + 2);
        if (wTotal >= MSG_HEADER_SIZE && wTotal <= pEncrypted->m_nCapacity)
            pEncrypted->m_wWritePos = wTotal;
        if (wTotal >= MSG_HEADER_SIZE && wTotal <= pEncrypted->m_nCapacity)
            pEncrypted->m_wReadPos = wTotal;
        *ppMsg = pEncrypted;
        return 1;
    }

    if (!bBlowFish && (*(*ppMsg)->m_pSize & MSG_ENCRYPTED))
    {
        // "Why do you keep asking to encrypt on a session that does not support encryption?"
        NetEngineLog(0x1000000,
                     "Encryption\xC0\xBB \xC1\xF6\xBF\xF8\xC7\xCF\xC1\xF6 \xBE\xCA\xB4\xC2 "
                     "\xBC\xBC\xBC\xC7\xC0\xCE\xB5\xA5 \xBF\xD6 \xC0\xDA\xB2\xD9\xB8\xB8 "
                     "\xBE\xCF\xC8\xA3\xC8\xAD \xC7\xCF\xB6\xF3\xB1\xB8 \xB1\xD7\xB7\xAF"
                     "\xB4\xC2 \xB0\xC5\xB3\xC4 \xB4\xEB\xC3\xBC! [msgid: 0x%x]",
                     (*ppMsg)->GetOpcode());
        (*ppMsg)->ClearEncryptFlag();
    }
    return nResult;
}

int CSockStream::DecodeRecvPacket(WORD* pwSize)
{
    CMsg* pMsg = m_pRecvMsg;
    WORD wSizeField = *pMsg->m_pSize;
    *pwSize = wSizeField & MSG_SIZE_MASK;
    if (m_pSession->m_bTrusted == 1)
        return 0;

    WORD wEncrypted = wSizeField >> 15;
    if (!wEncrypted && pMsg->GetOpcode() == SOCK_OP_FILE_DATA)
        return 0;

    if (wEncrypted)
    {
        if (!(m_Security.bOptions & SECURITY_OPT_BLOWFISH))
            return SOCK_ERR_NOT_SUPPORTED;
        DWORD dwPadded = CBlowFish::AlignUp8((WORD)((wSizeField & MSG_SIZE_MASK) + 6) - 2);
        if (dwPadded + 2 > 0x1000)
            return SOCK_ERR_BAD_SIZE;
        BYTE* pData = pMsg->PtrAt(2);
        m_Security.BlowFish.Decrypt(pData, pData, dwPadded);
    }

    if (!(m_Security.bOptions & SECURITY_OPT_COUNT_CRC))
        return 0;

    if (m_nRole == SOCK_ROLE_ACCEPTED)
    {
        BYTE bCount = m_pRecvMsg->GetCountByte();
        if (bCount != Security_NextCountByte(&m_Security))
            return SOCK_ERR_BAD_COUNT;

        BYTE* pData = m_pRecvMsg->PtrAt(0);
        BYTE bCrc = m_pRecvMsg->GetCrcByte();
        m_pRecvMsg->SetCrcByte(0);
        WORD wLen = (WORD)((*m_pRecvMsg->m_pSize & MSG_SIZE_MASK) + MSG_HEADER_SIZE);
        if (bCrc != Security_ComputeCrcByte(pData, &m_Security.Crc, wLen))
            return SOCK_ERR_BAD_CRC;
        return 0;
    }

    // Packets to the client carry no count/CRC.
    if (m_pRecvMsg->GetCountByte())
        return SOCK_ERR_BAD_COUNT;
    if (m_pRecvMsg->GetCrcByte())
        return SOCK_ERR_BAD_CRC;
    return 0;
}

int CSockStream::SendMsg(CMsg* pMsg)
{
    if (m_Security.bOptions && m_bHandshaked)
        return QueueMsg(pMsg);
    return SOCK_ERR_HANDSHAKE;
}

int CSockStream::PrepareOutgoingMsg(CMsg** ppMsg)
{
    if (m_bDisconnecting || !m_Socket.IsOpen())
        return SOCK_ERR_FAILED;

    int nEncoded = 0;
    if (m_bHandshaked == TRUE)
        nEncoded = EncodeOutgoingPacket(ppMsg);
    if (nEncoded != 0 && nEncoded != 1)
        return nEncoded;
    (*ppMsg)->m_dw24 = 0;
    if (!nEncoded)
        InterlockedIncrement(&(*ppMsg)->m_lRefCount);
    return 0;
}

int CSockStream::QueueMsg(CMsg* pMsg)
{
    CSingleLockBS lock(&m_csSend, TRUE);
    int nResult = PrepareOutgoingMsg(&pMsg);
    if (nResult)
        return nResult;

    NETENGINE_SOCKET_CONFIG* pConfig = NetEngine_GetSocketConfig(g_pNetEngine, m_nRole);
    const LONG nLimit = pConfig->nSendQueueLimit;
    if (pConfig->dwSendMode == 1 && nLimit != -1 && (DWORD)m_SendQueue.GetSize() > (DWORD)nLimit)
    {
        // The reference taken by PrepareOutgoingMsg (or the encrypted copy) is dropped.
        g_pNetEngine->ReleaseMsg(pMsg);
        // AgentServer 0x464ef0
        NetEngineLog(0x2000001, "NERR_PEER_DOESNT_RESPONSE - %d:%d", m_nRole, nLimit);
        return SOCK_ERR_PEER_NOT_RESPONDING;
    }

    m_SendQueue.Push(pMsg);
    return RequestSend();
}

// Lets a thread of the engine send the queue (NET_IO_POST). Under m_csSend.
int CSockStream::RequestSend()
{
    if (m_bSending)
        return 0;
    BeginIo();
    m_bSending = TRUE;
    if (m_Socket.AsyncPost(this))
        return 0;
    m_bSending = FALSE;
    EndIo();
    return SOCK_ERR_FAILED;
}

// Sends the next part of the queue; m_bSending is FALSE afterwards when there was none. Under m_cs.
int CSockStream::SendNext()
{
    {
        CSingleLockBS lock(&m_csSend, TRUE);
        const int nResult = FillSendBuffer();
        if (nResult || !m_SendBuf.nUsed)
        {
            m_bSending = FALSE;
            return nResult;
        }
    }
    BeginIo();
    if (m_Socket.AsyncSend(m_SendBuf.aData, m_SendBuf.nUsed, this))
        return 0;
    StopSending();
    EndIo();
    return SOCK_ERR_FAILED;
}

void CSockStream::StopSending()
{
    CSingleLockBS lock(&m_csSend, TRUE);
    m_bSending = FALSE;
}

int CSockStream::SendFile(IFile* pFile, BOOL bSeek)
{
    CSingleLockBS lock(&m_cs, TRUE);
    CSingleLockBS lockSend(&m_csSend, TRUE);
    if (pFile && pFile->IsOpen())
    {
        if (bSeek)
            pFile->Seek(GetOwnerSessionID());
        int nResult = SendNextFileBlock(0);
        return nResult ? nResult : RequestSend();
    }

    // "... is not a valid file!"
    NetEngineLog(0x2000000, "CSockStream::SendFile() - Valid File \xC0\xCC \xBE\xC6\xB4\xCF"
                            "\xB4\xD9!");
    return SOCK_ERR_INVALID_FILE;
}

void CSockStream::OnNetIo(int nOp, void*, bool bOk, DWORD dwBytes)
{
    if (nOp == NET_IO_ACCEPT)
    {
        SetupHandlers();
        CSockListener* pListener = NetEngine_GetListener(g_pNetEngine);
        if (pListener)
            pListener->OnAccepted(this, bOk);
        else
            CloseAndRelease();
        EndIo();
        return;
    }

    DWORD dwReason = 0;
    {
        CSingleLockBS lock(&m_cs, TRUE);
        const BOOL bSend = nOp != NET_IO_RECV;      // NET_IO_POST: RequestSend
        if (!bSend)
            m_bReceiving = FALSE;
        else
            m_SendBuf.DropFront(dwBytes);

        if (m_bDisconnecting)
        {
            // Disconnect: after the queued messages the peer sees the end, then the receive waits for
            // the end from the peer. What still arrives is dropped.
            if (bSend)
            {
                if (!bOk)
                    StopSending();
                if (!bOk || SendNext() || !m_bSending)
                    m_Socket.ShutdownSend();
            }
            else if (!bOk || !dwBytes || PostRecv())
            {
                dwReason = 6;
            }
        }
        else if (!m_pSession || !m_Socket.IsOpen())
        {
            // closed meanwhile
            if (bSend)
                StopSending();
        }
        else if (!bOk)
        {
            if (bSend)
                StopSending();
            dwReason = 3;
        }
        else
        {
            int nResult = SOCK_ERR_NO_DATA;
            if (bSend)
            {
                nResult = SendNext();
            }
            else if (dwBytes)
            {
                nResult = ProcessRecvData(dwBytes);
            }
            if (nResult & 0x8000)
                dwReason = (DWORD)(WORD)nResult << 16;
        }
    }
    if (dwReason)
        NetEngine_CloseSession(GetOwnerSessionID(), dwReason);
    EndIo();
}

BOOL CSockStream::PeekSendQueue()
{
    if (m_pSendMsg)
        return TRUE;
    return m_SendQueue.Pop(m_pSendMsg) && m_pSendMsg;
}

// Copies queued messages into the send buffer. Under m_cs and m_csSend.
int CSockStream::FillSendBuffer()
{
    int nNeed = 0;
    while (PeekSendQueue())
    {
        CMsg* pMsg = m_pSendMsg;
        WORD wSizeField = *pMsg->m_pSize;
        if (wSizeField & MSG_ENCRYPTED)
            nNeed = WireSizeEncrypted(wSizeField) - m_nSendMsgOffset;
        else if (pMsg)
            nNeed = WireSizePlain(wSizeField) - m_nSendMsgOffset;

        const BYTE* pSrc = pMsg->PtrAt(m_nSendMsgOffset);
        int nCopy = nNeed;
        if (nNeed)
        {
            int nOver = m_SendBuf.nUsed + nNeed - SOCK_IO_BUFFER_SIZE;
            if (nOver > 0)
                nCopy = nNeed - nOver;
            if (nCopy > 0)
            {
                memcpy(m_SendBuf.aData + m_SendBuf.nUsed, pSrc, nCopy);
                m_SendBuf.nUsed += nCopy;
            }
            else
            {
                nCopy = 0;
            }
        }
        m_nSendMsgOffset += nCopy;
        if (nCopy != nNeed)
            break;

        const bool fileBlock = pMsg->m_dw24 == 1;
        m_pSendMsg = NULL;
        m_nSendMsgOffset = 0;
        g_pNetEngine->ReleaseMsg(pMsg);
        if (fileBlock && !m_bDisconnecting)
        {
            int result = SendNextFileBlock(WireSizePlain(wSizeField));
            if (result)
                return result;
        }
    }

    return 0;
}

// _OnFileSent: a block of dwBytes (0: none yet) is on its way; queues the next one of the session's
// file.
int CSockStream::SendNextFileBlock(DWORD dwBytes)
{
    CSession* pSession = m_pSession;
    if (!pSession)
    {
        // "... the bound session is NULL!"
        NetEngineLog(0x2000000, "CSockStream::_OnFileSent() - Bind\xB5\xC8 \xBC\xBC\xBC\xC7"
                                "\xC0\xCC NULL\xC0\xCC\xB4\xD9!");
        return SOCK_ERR_NULL;
    }

    IFile* pFile = pSession->m_pFile;
    if (!pFile)
    {
        // "... the session's WorkingFile is NULL"
        NetEngineLog(0x2000000, "CSockStream::_OnFileSent() - Session\xC0\xC7 WorkingFile"
                                "\xC0\xCC NULL\xC0\xCC\xB4\xD9");
        return SOCK_ERR_NO_FILE;
    }

    DWORD dwData = dwBytes ? dwBytes - MSG_HEADER_SIZE : 0;
    if (pSession->AddSent(dwData) == TRUE)
    {
        pSession->FinishTransfer(1);
        return 0;
    }

    CMsg* pMsg = g_pNetEngine->AllocMsg(FALSE);
    if (!pMsg)
        return SOCK_ERR_TOO_MANY;
    pMsg->SetOpcode(SOCK_OP_FILE_DATA);
    BYTE* pDst = pMsg->m_pData + pMsg->m_wWritePos;
    int nRead = pFile->Read(GetOwnerSessionID(), pDst);
    if (nRead <= 0 || nRead > MSG_SIZE_MASK || nRead + MSG_HEADER_SIZE > pMsg->m_nCapacity)
    {
        g_pNetEngine->ReleaseMsg(pMsg);
        return SOCK_ERR_INVALID_FILE;
    }
    WORD wRead = (WORD)nRead;
    *pMsg->m_pSize = (*pMsg->m_pSize & MSG_ENCRYPTED) | wRead;
    pMsg->m_dw24 = 1;
    pMsg->m_wReadPos = (WORD)(wRead + MSG_HEADER_SIZE);
    pMsg->m_wWritePos = pMsg->m_wReadPos;

    m_SendQueue.Push(pMsg);
    return 0;
}

int CSockStream::PostRecv()
{
    // Disconnect drops what arrives.
    if (m_bDisconnecting)
        m_RecvBuf.Reset();
    m_RecvBuf.Compact();
    BeginIo();
    m_bReceiving = TRUE;
    if (m_Socket.AsyncRecv(m_RecvBuf.aData + m_RecvBuf.nUsed, SOCK_IO_BUFFER_SIZE - m_RecvBuf.nUsed,
                           this))
    {
        return 0;
    }
    m_bReceiving = FALSE;
    EndIo();
    return SOCK_ERR_FAILED;
}

int CSockStream::ProcessRecvData(DWORD dwBytes)
{
    m_dwLastRecvTick = GetTickCount();
    if (!m_pTask)
        return SOCK_ERR_NO_TASK;
    m_RecvBuf.nUsed += dwBytes;

    CSockIoBuffer& o = m_RecvBuf;
    int nResult;
    for (;;)
    {
        CMsg* pMsg = m_pRecvMsg;
        if (pMsg)
        {
            int nNeed;
            if ((m_Security.bOptions & SECURITY_OPT_BLOWFISH) && (*pMsg->m_pSize & MSG_ENCRYPTED))
                nNeed = WireSizeEncrypted(*pMsg->m_pSize) - m_nRecvMsgOffset;
            else
                nNeed = WireSizePlain(*pMsg->m_pSize) - m_nRecvMsgOffset;

            if (pMsg->m_wWritePos > pMsg->m_nCapacity)
                BSAssertFail();
            if (nNeed > (WORD)(pMsg->m_nCapacity - pMsg->m_wWritePos))
            {
                nResult = SOCK_ERR_BAD_SIZE;
                goto failed;
            }

            BYTE* pDst = m_pRecvMsg->PtrAt(m_nRecvMsgOffset);
            int nCopy = nNeed;
            if (nNeed)
            {
                if (o.nUsed == o.nRead)
                {
                    nCopy = 0;
                }
                else
                {
                    int nAvail = o.GetUnread();
                    if (nNeed > nAvail)
                        nCopy = nAvail;
                    memcpy(pDst, o.aData + o.nRead, nCopy);
                    o.nRead += nCopy;
                }
            }
            m_nRecvMsgOffset += nCopy;
            if (nCopy != nNeed)
                return PostRecv();

            WORD wSize = 0;
            nResult = DecodeRecvPacket(&wSize);
            if (nResult)
                goto failed;

            if (m_pRecvMsg->m_nCapacity < MSG_HEADER_SIZE)
            {
                nResult = SOCK_ERR_BAD_SIZE;
                goto failed;
            }
            m_pRecvMsg->m_wReadPos = MSG_HEADER_SIZE;
            if (wSize + MSG_HEADER_SIZE > m_pRecvMsg->m_nCapacity)
            {
                nResult = SOCK_ERR_BAD_SIZE;
                goto failed;
            }
            m_pRecvMsg->m_wWritePos = (WORD)(wSize + MSG_HEADER_SIZE);
            m_pRecvMsg->m_dwSessionID = GetOwnerSessionID();
            nResult = (this->*m_pfnOnMsg)(m_pRecvMsg);
            if (nResult)
                goto failed;
            m_pRecvMsg = NULL;
            m_nRecvMsgOffset = 0;
        }

        if (o.GetUnread() < MSG_HEADER_SIZE)
            return PostRecv();

        // Next packet: its header first.
        pMsg = g_pNetEngine->AllocMsg(FALSE);
        if (!pMsg)
            return SOCK_ERR_TOO_MANY;
        m_pRecvMsg = pMsg;
        BYTE* pDst = pMsg->PtrAt(0);
        int nCopy = MSG_HEADER_SIZE;
        if (o.nUsed == o.nRead)
        {
            nCopy = 0;
        }
        else
        {
            int nAvail = o.GetUnread();
            if (nAvail < MSG_HEADER_SIZE)
                nCopy = nAvail;
            memcpy(pDst, o.aData + o.nRead, nCopy);
            o.nRead += nCopy;
        }
        m_nRecvMsgOffset = nCopy;

        WORD wTotal = (WORD)((*m_pRecvMsg->m_pSize & MSG_SIZE_MASK) + MSG_HEADER_SIZE);
        if (wTotal > MSG_INLINE_BUF_SIZE)
        {
            if (wTotal > MSG_SIZE_MASK)
            {
                nResult = SOCK_ERR_BAD_SIZE;
                goto failed;
            }
            m_pRecvMsg->AllocLargeBuffer(wTotal);
        }
    }

failed:
    ReleaseMsgToEngine(m_pRecvMsg);
    m_pRecvMsg = NULL;
    m_nRecvMsgOffset = 0;
    return nResult;
}

int CSockStream::OnMsgReceivedBeforeHandshake(CMsg* pMsg)
{
    CSingleLockBS lockSend(&m_csSend, TRUE);        // the keys
    int nResult = 0;
    BYTE bDone = 0;

    if (m_nRole == SOCK_ROLE_CONNECTED)
    {
        // client: the server's options (first 0x5000) or its proof (second 0x5000)
        WORD wOpcode = pMsg->GetOpcode();
        if (wOpcode != SOCK_OP_HANDSHAKE)
        {
            NetEngineLog(0x1000000, "_OnMsgReceivedBeforeHandshake() - Handshake \xC0\xCC\xC0\xFC"
                                    "\xBF\xA1 \xC0\xCC\xBB\xF3\xC7\xD1 \xB8\xDE\xBD\xC3\xC1\xF6"
                                    "\xB0\xA1 \xB3\xAF\xBE\xC6\xBF\xD4\xB4\xD9[MsgID: 0x%x]",
                         wOpcode);
            goto failed;
        }

        SECURITY_HANDSHAKE_PARAM param;
        param.bOptions = 0;
        param.dwCountSeed = 0;
        param.dwCrcSeed = 0;
        memset(param.BlowFishKey, 0, sizeof(param.BlowFishKey));
        pMsg->Read(param.bOptions);
        if (param.bOptions & SECURITY_OPT_BLOWFISH)
            pMsg->ReadBytes(param.BlowFishKey, 8);
        if (param.bOptions & SECURITY_OPT_COUNT_CRC)
        {
            pMsg->Read(param.dwCountSeed);
            pMsg->Read(param.dwCrcSeed);
        }

        if (param.bOptions & SECURITY_OPT_CHALLENGE)
        {
            unsigned __int64 qwProof = 0;
            pMsg->Read(qwProof);
            if (!m_KeyRecipient.CheckPeerValue(&qwProof))
            {
                NetEngineLog(0x1000000, "ACTIVE_SESSION::_OnMsgReceivedBeforeHandshake() - "
                                        "Handshake ServerSignature Error[MsgID: 0x%x]",
                             pMsg->GetOpcode());
                goto failed;
            }

            BYTE key[8];
            m_KeyRecipient.GetFinalKey(key);
            m_Security.BlowFish.Initialize(key);

            CMsg* pAccept = g_pNetEngine->AllocMsg(FALSE);
            if (!pAccept)
                return SOCK_ERR_TOO_MANY;
            pAccept->SetOpcode(SOCK_OP_HANDSHAKE_ACCEPT);
            SignPacket(pAccept, &m_Security);
            nResult = QueueMsg(pAccept);
            ReleaseMsgToEngine(pAccept);
            bDone = 1;
        }
        else
        {
            Security_ApplyHandshakeFlags(&m_Security, &param);
            if (param.bOptions & SECURITY_OPT_KEY_EXCHANGE)
            {
                KEYEXCHANGE_SERVER_PARAM server;
                pMsg->Read(server);
                m_KeyRecipient.AcceptServerParams(&server);
                KEYEXCHANGE_CHALLENGE challenge;
                m_KeyRecipient.MakeResponse(&challenge);

                CMsg* pReply = g_pNetEngine->AllocMsg(FALSE);
                if (!pReply)
                    return SOCK_ERR_TOO_MANY;
                pReply->SetOpcode(SOCK_OP_HANDSHAKE);
                pReply->WriteBytes(&challenge, sizeof(challenge));
                SignPacket(pReply, &m_Security);
                nResult = QueueMsg(pReply);
                ReleaseMsgToEngine(pReply);
            }
            else
            {
                CMsg* pAccept = g_pNetEngine->AllocMsg(FALSE);
                if (!pAccept)
                    return SOCK_ERR_TOO_MANY;
                pAccept->SetOpcode(SOCK_OP_HANDSHAKE_ACCEPT);
                if (param.bOptions & SECURITY_OPT_COUNT_CRC)
                {
                    SignPacket(pAccept, &m_Security);
                }
                else
                {
                    pAccept->SetCountByte(0);
                    pAccept->SetCrcByte(0);
                }
                nResult = QueueMsg(pAccept);
                ReleaseMsgToEngine(pAccept);
                bDone = 1;
            }
        }
    }
    else
    {
        // server: the client's key exchange answer or its final 0x9000
        BYTE bState = m_bHandshakeState;
        if (!bState)
        {
            NetEngineLog(0x1000000, "_OnMsgReceivedBeforeHandshake() - Initialize [MsgID: 0x%x]",
                         pMsg->GetOpcode());
            goto failed;
        }

        WORD wOpcode = pMsg->GetOpcode();
        if (wOpcode == SOCK_OP_HANDSHAKE)
        {
            if (!(bState & SECURITY_HS_BLOWFISH) || !(bState & SECURITY_HS_COUNT_CRC)
                || !(bState & SECURITY_HS_KEY_EXCHANGE))
            {
                NetEngineLog(0x1000000,
                             "_OnMsgReceivedBeforeHandshake() - Handshake Failed:%d [MsgID: 0x%x]",
                             bState, SOCK_OP_HANDSHAKE);
                goto failed;
            }
            WORD wSize = pMsg->GetPayloadSize();
            if (wSize != sizeof(KEYEXCHANGE_CHALLENGE))
            {
                NetEngineLog(0x1000000, "_OnMsgReceivedBeforeHandshake() - Handshake Recipient "
                                        "Size:%d [MsgID: 0x%x]",
                             wSize, SOCK_OP_HANDSHAKE);
                goto failed;
            }

            KEYEXCHANGE_CHALLENGE challenge;
            pMsg->Read(challenge);
            if (!m_KeySender.VerifyChallenge(&challenge))
            {
                NetEngineLog(0x1000000, "_OnMsgReceivedBeforeHandshake() - Handshake "
                                        "RecipientInfo Error [MsgID: 0x%x]",
                             pMsg->GetOpcode());
                goto failed;
            }

            CMsg* pReply = g_pNetEngine->AllocMsg(FALSE);
            if (!pReply)
                return SOCK_ERR_TOO_MANY;
            pReply->SetOpcode(SOCK_OP_HANDSHAKE);
            BYTE bOptions = SECURITY_OPT_CHALLENGE;
            pReply->WriteBytes(&bOptions, 1);
            BYTE proof[8];
            m_KeySender.MakeChallenge(proof);
            pReply->WriteBytes(proof, 8);
            nResult = QueueMsg(pReply);
            ReleaseMsgToEngine(pReply);

            BYTE key[8];
            m_KeySender.GetFinalKey(key);
            m_Security.BlowFish.Initialize(key);
            m_bHandshakeState |= SECURITY_HS_CHALLENGE;
        }
        else if (wOpcode == SOCK_OP_HANDSHAKE_ACCEPT)
        {
            if (!Security_ModeCheck(NetEngine_GetSecurityMode(g_pNetEngine), m_bHandshakeState))
            {
                NetEngineLog(0x1000000, "SecurityModeCheck - Mode:%d, Handshake:%d",
                             NetEngine_GetSecurityMode(g_pNetEngine), m_bHandshakeState);
                goto failed;
            }
            bDone = 1;
        }
        else
        {
            NetEngineLog(0x1000000, "_OnMsgReceivedBeforeHandshake() - Handshake \xC0\xCC\xC0\xFC"
                                    "\xBF\xA1 \xC0\xCC\xBB\xF3\xC7\xD1 \xB8\xDE\xBD\xC3\xC1\xF6"
                                    "\xB0\xA1 \xB3\xAF\xBE\xC6\xBF\xD4\xB4\xD9[MsgID: 0x%x]",
                         wOpcode);
            goto failed;
        }
    }

    if (nResult)
        return nResult;
    ReleaseMsgToEngine(pMsg);
    if (bDone)
        SetHandshaked();
    return nResult;

failed:
    m_bHandshakeState = 0;
    return SOCK_ERR_HANDSHAKE;
}

// Session_OnMsgReceivedAfterHandshake
int CSockStream::OnMsgReceivedAfterHandshake(CMsg* pMsg)
{
    if (pMsg->GetOpcode() == SOCK_OP_FILE_DATA)
        return HandleFileTransferData(pMsg);
    // SECURITY: 0x1002-0x1006 are local session events (SESSION_EVENT_CLOSED, _HANDSHAKED,
    // _FILE_PROGRESS, _FILE_DONE, _FILE_FAILED), posted in-process by CSession::PostEvent. They
    // are never a legitimate wire opcode (0x1001 is the file-data path handled above). Received
    // from the network they would be dispatched to the session-event handlers - e.g.
    // CServerProcessMain::OnMsg_1005 reads a raw IFile* out of the packet. Drop the packet and
    // close the session; locally posted events do not pass through here, so they are unaffected.
    WORD wOpcode = pMsg->GetOpcode();
    if (wOpcode >= SESSION_EVENT_CLOSED && wOpcode <= SESSION_EVENT_FILE_FAILED)
    {
        NetEngineLog(0x1000000,
                     "session %u sent local-event opcode 0x%X from the network; closing",
                     GetOwnerSessionID(), wOpcode);
        return SOCK_ERR_NO_HANDLER;
    }
    if (!m_pTask || !m_pTask->m_pQueue || !m_pTask->m_pQueue->Push(pMsg))
        return SOCK_ERR_NO_HANDLER;
    return 0;
}

// Session_SetHandshakedAndNotify
void CSockStream::SetHandshaked()
{
    m_bHandshaked = TRUE;
    m_pfnOnMsg = &CSockStream::OnMsgReceivedAfterHandshake;
    m_pSession->PostHandshakeEvent();
}

// Session_SetProactorLocked
void CSockStream::SetSession(CSession* pSession)
{
    m_pSession = pSession;
}

void CSockStream::SetTask(CTask* pTask)
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_pTask = pTask;
}
