#include "SMCNet.h"
#include <string.h>

#pragma comment(lib, "ws2_32.lib")

namespace
{
    const WORD kMsgSizeMask = 0x7FFF;
    const WORD kMsgEncrypted = 0x8000;

    void ResetSecurityState(SECURITY_STATE& sec)
    {
        sec.bOptions = 0;
        sec.bCount = 0;
        sec.bCountMul = 0;
        sec.bCountAdd = 0;
        sec.Crc.dwSeed = 0;
        sec.Crc.dwValue = 0xFFFFFFFF;
    }

    bool RecvExact(SOCKET s, void* pBuf, int nLen)
    {
        BYTE* pOut = (BYTE*)pBuf;
        int nTotal = 0;
        while (nTotal < nLen)
        {
            int nGot = recv(s, (char*)(pOut + nTotal), nLen - nTotal, 0);
            if (nGot <= 0)
                return false;
            nTotal += nGot;
        }
        return true;
    }
}

CSMCNet::CSMCNet()
    : m_sock(INVALID_SOCKET),
      m_bHandshakeDone(false),
      m_bSessionConnected(false),
      m_dwLastPingTick(0),
      m_pArch(NULL)
{
    ResetSecurityState(m_security);
    if (!g_bSecurityCrcTableBuilt)
        Security_BuildCrcTable();

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

CSMCNet::~CSMCNet()
{
    Disconnect();
    WSACleanup();
}

bool CSMCNet::Connect(const char* pszIP, WORD wPort)
{
    Disconnect();
    if (!pszIP || !pszIP[0] || wPort == 0)
        return false;

    m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_sock == INVALID_SOCKET)
        return false;

    sockaddr_in addr = { 0 };
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(wPort);
    addr.sin_addr.s_addr = inet_addr(pszIP);

    if (connect(m_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        int nErr = WSAGetLastError();
        Disconnect();
        WSASetLastError(nErr);
        return false;
    }
    return true;
}

void CSMCNet::Disconnect()
{
    if (m_sock != INVALID_SOCKET)
    {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
    ResetSecurityState(m_security);
    m_bHandshakeDone = false;
}

bool CSMCNet::HasPendingData() const
{
    return WaitForData(0);
}

bool CSMCNet::WaitForData(DWORD dwTimeoutMs) const
{
    if (m_sock == INVALID_SOCKET)
        return false;
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(m_sock, &readSet);
    timeval tv;
    tv.tv_sec = (long)(dwTimeoutMs / 1000);
    tv.tv_usec = (long)((dwTimeoutMs % 1000) * 1000);
    return select(0, &readSet, NULL, NULL, &tv) > 0;
}

bool CSMCNet::SendPacket(WORD wOpcode, const void* pPayload, WORD wPayloadSize, bool bEncrypt)
{
    if (m_sock == INVALID_SOCKET)
        return false;

    std::vector<BYTE> vecBuf;
    WORD wWireSize = wPayloadSize & kMsgSizeMask;

    if (bEncrypt && (m_security.bOptions & SECURITY_OPT_BLOWFISH))
    {
        WORD wPlain = (WORD)(wPayloadSize + 4);
        WORD wPadded = (WORD)CBlowFish::AlignUp8(wPlain);
        vecBuf.resize(2 + wPadded, 0);
        WORD wHeaderSize = wWireSize | kMsgEncrypted;
        memcpy(&vecBuf[0], &wHeaderSize, 2);
        memcpy(&vecBuf[2], &wOpcode, 2);
        vecBuf[4] = 0;
        vecBuf[5] = 0;
        if (wPayloadSize > 0 && pPayload)
            memcpy(&vecBuf[6], pPayload, wPayloadSize);

        if (m_security.bOptions & SECURITY_OPT_COUNT_CRC)
        {
            vecBuf[4] = Security_NextCountByte(&m_security);
            vecBuf[5] = 0;
            vecBuf[5] = Security_ComputeCrcByte(&vecBuf[0], &m_security.Crc, (DWORD)(6 + wPayloadSize));
        }

        std::vector<BYTE> vecEnc(wPadded);
        m_security.BlowFish.Encrypt(&vecBuf[2], &vecEnc[0], wPlain);
        memcpy(&vecBuf[2], &vecEnc[0], wPadded);
    }
    else
    {
        vecBuf.resize(6 + wPayloadSize, 0);
        memcpy(&vecBuf[0], &wWireSize, 2);
        memcpy(&vecBuf[2], &wOpcode, 2);
        vecBuf[4] = 0;
        vecBuf[5] = 0;
        if (wPayloadSize > 0 && pPayload)
            memcpy(&vecBuf[6], pPayload, wPayloadSize);

        if (m_security.bOptions & SECURITY_OPT_COUNT_CRC)
        {
            vecBuf[4] = Security_NextCountByte(&m_security);
            vecBuf[5] = 0;
            vecBuf[5] = Security_ComputeCrcByte(&vecBuf[0], &m_security.Crc, (DWORD)vecBuf.size());
        }
    }

    int nSent = send(m_sock, (const char*)&vecBuf[0], (int)vecBuf.size(), 0);
    return nSent == (int)vecBuf.size();
}

bool CSMCNet::HandleHandshakePacket(const std::vector<BYTE>& vecPayload)
{
    if (vecPayload.empty())
        return false;

    size_t pos = 0;
    SECURITY_HANDSHAKE_PARAM param;
    memset(&param, 0, sizeof(param));
    param.bOptions = vecPayload[pos++];

    if (param.bOptions & SECURITY_OPT_BLOWFISH)
    {
        if (pos + 8 > vecPayload.size()) return false;
        memcpy(param.BlowFishKey, &vecPayload[pos], 8);
        pos += 8;
    }
    if (param.bOptions & SECURITY_OPT_COUNT_CRC)
    {
        if (pos + 8 > vecPayload.size()) return false;
        memcpy(&param.dwCountSeed, &vecPayload[pos], 4); pos += 4;
        memcpy(&param.dwCrcSeed, &vecPayload[pos], 4);   pos += 4;
    }

    if (param.bOptions & SECURITY_OPT_CHALLENGE)
    {
        if (pos + 8 > vecPayload.size()) return false;
        unsigned __int64 qwProof = 0;
        memcpy(&qwProof, &vecPayload[pos], 8);
        if (!m_keyRecipient.CheckPeerValue(&qwProof))
            return false;

        BYTE key[8] = { 0 };
        m_keyRecipient.GetFinalKey(key);
        m_security.BlowFish.Initialize(key);

        SendPacket(0x9000, NULL, 0, false);
        m_bHandshakeDone = true;
        return true;
    }

    Security_ApplyHandshakeFlags(&m_security, &param);
    if (param.bOptions & SECURITY_OPT_KEY_EXCHANGE)
    {
        if (pos + sizeof(KEYEXCHANGE_SERVER_PARAM) > vecPayload.size())
            return false;
        KEYEXCHANGE_SERVER_PARAM server;
        memcpy(&server, &vecPayload[pos], sizeof(server));
        m_keyRecipient.AcceptServerParams(&server);

        KEYEXCHANGE_CHALLENGE challenge;
        m_keyRecipient.MakeResponse(&challenge);
        SendPacket(0x5000, &challenge, sizeof(challenge), false);
        return true;
    }

    SendPacket(0x9000, NULL, 0, false);
    m_bHandshakeDone = true;
    return true;
}

bool CSMCNet::RecvPacket(WORD& wOpcodeOut, std::vector<BYTE>& vecPayloadOut)
{
    if (m_sock == INVALID_SOCKET)
        return false;

    WORD wRawSize = 0;
    if (!RecvExact(m_sock, &wRawSize, 2))
        return false;

    bool bEncrypted = (wRawSize & kMsgEncrypted) != 0;
    WORD wPayloadSize = wRawSize & kMsgSizeMask;

    if (bEncrypted && (m_security.bOptions & SECURITY_OPT_BLOWFISH))
    {
        WORD wPadded = (WORD)CBlowFish::AlignUp8((DWORD)(wPayloadSize + 4));
        std::vector<BYTE> vecEnc(wPadded);
        if (!RecvExact(m_sock, &vecEnc[0], wPadded))
            return false;
        std::vector<BYTE> vecDec(wPadded);
        m_security.BlowFish.Decrypt(&vecEnc[0], &vecDec[0], wPadded);
        memcpy(&wOpcodeOut, &vecDec[0], 2);
        vecPayloadOut.resize(wPayloadSize);
        if (wPayloadSize > 0)
            memcpy(&vecPayloadOut[0], &vecDec[4], wPayloadSize);
    }
    else
    {
        BYTE abSub[4] = { 0 };
        if (!RecvExact(m_sock, abSub, 4))
            return false;
        memcpy(&wOpcodeOut, &abSub[0], 2);
        vecPayloadOut.resize(wPayloadSize);
        if (wPayloadSize > 0 && !RecvExact(m_sock, &vecPayloadOut[0], wPayloadSize))
            return false;
    }

    if (wOpcodeOut == 0x5000)
    {
        if (!HandleHandshakePacket(vecPayloadOut))
            return false;
    }

    return true;
}

CMsg* CSMCNet::AllocMsg(WORD wOpcode)
{
    CMsg* pMsg = new CMsg();
    pMsg->Reset();
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

void CSMCNet::FreeMsg(CMsg* pMsg)
{
    delete pMsg;
}

bool CSMCNet::SendMsg(CMsg* pMsg)
{
    if (!pMsg)
        return false;

    WORD wOpcode = pMsg->GetOpcode();
    WORD wPayloadSize = (pMsg->m_wWritePos > MSG_HEADER_SIZE)
        ? (WORD)(pMsg->m_wWritePos - MSG_HEADER_SIZE)
        : 0;
    const void* pPayload = (wPayloadSize > 0) ? (pMsg->m_pData + MSG_HEADER_SIZE) : NULL;

    bool bSent = SendPacket(wOpcode, pPayload, wPayloadSize, false);
    if (bSent)
        UpdateLastPingTick();
    FreeMsg(pMsg);
    return bSent;
}

bool CSMCNet::RelayMsg(WORD wShardID, CMsg* pMsg)
{
    if (!pMsg)
        return false;

    if (!m_pArch)
    {
        FreeMsg(pMsg);
        return false;
    }

    CERT_SHARD* pShard = m_pArch->FindShard(wShardID);
    if (!pShard)
    {
        FreeMsg(pMsg);
        return false;
    }

    SERVER_BODY* pBody = m_pArch->FindBody(pShard->wManagerID);
    if (!pBody)
    {
        FreeMsg(pMsg);
        return false;
    }

    WORD wTargetOpcode = pMsg->GetOpcode();
    WORD wUnread = pMsg->GetUnreadSize();
    std::vector<BYTE> vecRelay(4 + wUnread, 0);
    memcpy(&vecRelay[0], &pBody->wID, 2);
    memcpy(&vecRelay[2], &wTargetOpcode, 2);
    if (wUnread > 0)
        memcpy(&vecRelay[4], pMsg->m_pData + pMsg->m_wReadPos, wUnread);

    bool bSent = SendPacket(0x7203, &vecRelay[0], (WORD)vecRelay.size(), false);
    FreeMsg(pMsg);
    return bSent;
}
