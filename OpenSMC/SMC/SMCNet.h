#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>
#include "BSNet/security/Security.h"
#include "BSNet/security/KeyExchange.h"
#include "BSNet/Msg.h"
#include "../include/SMArch.h"

class CSMCNet : public ISMNet
{
public:
    CSMCNet();
    ~CSMCNet();

    void SetArchProvider(ISMArchProvider* pArch) { m_pArch = pArch; }

    bool Connect(const char* pszIP, WORD wPort);
    void Disconnect();
    bool IsHandshakeDone() const { return m_bHandshakeDone; }
    bool HasPendingData() const;
    bool WaitForData(DWORD dwTimeoutMs) const;
    bool RecvPacket(WORD& wOpcodeOut, std::vector<BYTE>& vecPayloadOut);

    // ISMNet (+0x00 .. +0x2C)
    virtual int   Start() { return 0; }
    virtual void  Stop() { Disconnect(); }
    virtual CMsg* AllocMsg(WORD wOpcode);
    virtual void  FreeMsg(CMsg* pMsg);
    virtual bool  SendMsg(CMsg* pMsg);
    virtual bool  RelayMsg(WORD wShardID, CMsg* pMsg);
    virtual void  SetConnected(bool bConnected) { m_bSessionConnected = bConnected; }
    virtual bool  IsConnected() const { return m_sock != INVALID_SOCKET; }
    virtual void  UpdateLastPingTick() { m_dwLastPingTick = GetTickCount(); }
    virtual DWORD GetLastPingTick() const { return m_dwLastPingTick; }
    virtual DWORD GetGlobalSessionID() const { return 0; }
    virtual void* GetNetEngine() { return NULL; }
    virtual void* GetReserved30() { return NULL; }
    virtual bool  SendPacket(WORD wOpcode, const void* pPayload, WORD wPayloadSize, bool bEncrypt = false);

private:
    bool HandleHandshakePacket(const std::vector<BYTE>& vecPayload);

    SOCKET           m_sock;
    SECURITY_STATE   m_security;
    CKeyRepicient    m_keyRecipient;
    bool             m_bHandshakeDone;
    bool             m_bSessionConnected;
    DWORD            m_dwLastPingTick;
    ISMArchProvider* m_pArch;
};
