#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/PoolStl.h"
#include "ClientNet/ClientNetBase.h"
#include "ClientNetData.h"

typedef CLauncherNetDataBase::GatewayAddrMap GatewayAddrMap;

// Shared status block next to the network object (0x50ca70, 0x3C bytes); see
// SClientNetSharedBase.
struct CLIENTNET_SHARED : public SClientNetSharedBase<LString>
{
};

C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, dwFileCount) == 0x20);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, pCurrentFile) == 0x2C);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, b34) == 0x34);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, dw38) == 0x38);
C_ASSERT(sizeof(CLIENTNET_SHARED) == 0x3C);

// The launcher's network object (g_ClientNet 0x50cab0, vftable 32 slots). The framework base
// has the slots 0..28 (launcher addresses: Start 0x402420, Shutdown 0x402950, RequestShardList /
// RequestShardListPing 0x402be0 / 0x402c50, Reconnect 0x402cc0, OpenDatagram 0x402e70,
// PostConnectDownload / PostCancelDownload 0x402b70 / 0x402ba0, AllocMsg 0x402980, ReleaseMsg
// 0x4029b0, SendMsg 0x4029d0, GetRecvQueue .. GetShared 0x402e00, 0x402200, 0x402210, 0x402220,
// 0x402230, CreatePeerMsg 0x402eb0, SendToPeer 0x402f60, SendPeerHello 0x403010,
// GetLocalAddress 0x402fe0, BroadcastToPeers 0x403040, HelloAllPeers 0x403150, GetFileTime /
// IsFileTime 0x402240 / 0x402260, GetNotices .. IsConnecting 0x402e10, 0x402e20, 0x402e30,
// 0x402970); the launcher adds the login of slot 4 and the slots 29..31.
class CClientNet : public CClientNetBase<CClientNetData, CLIENTNET_SHARED>
{
public:
    // 0x4022d0 (dynamic initialiser of g_ClientNet)
    CClientNet();

    // 0x402a30: 0x6102 {locale, ID, password, shard, byFlag} to the gateway; remembers the ID
    // (lower case), the password and the flag.
    virtual bool Login(const char* pszID, const char* pszPassword, WORD wShardID,
                       BYTE byFlag);                                                // 4

    // 0x4022b0: copies the 0x6902 data (+34..+3B) as two dwords.
    virtual void GetShared34(DWORD* pdw);                                           // 29
    // 0x401000
    virtual void SetShardListFormat(DWORD dwFormat);                                // 30
    // 0x402390, scalar deleting 0x402370
    virtual ~CClientNet();                                                          // 31
};

C_ASSERT(FIELD_OFFSET(CClientNet, m_NetEngine) == 8);
C_ASSERT(sizeof(CClientNet) == 0x3E0);

// 0x50ca70
extern CLIENTNET_SHARED g_ClientNetShared;
// 0x50cab0
extern CClientNet g_ClientNet;
// 0x4cb9f8
extern CClientNet* g_pClientNet;
