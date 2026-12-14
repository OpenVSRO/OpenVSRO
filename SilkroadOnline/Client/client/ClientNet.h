#pragma once

#include <winsock2.h>
#include <windows.h>

#include "Common/Framework/ClientNetBase.h"
#include "client/ClientNetData.h"
#include "client/SServerNotice.h"

typedef CClientNetDataBaseClient::GatewayAddrMap GatewayAddrMap;

// The client's opcodes sent by CClientNet.
enum
{
    GATEWAY_MSG_STRING_REQ          = 0x6323,   // CClientNet::SendStringRequest
};

// Shared status block next to the network object (0x115E460, 0x3C bytes); see
// SClientNetSharedBase. Its 0x6902 data (+34..+3B) is the SServerNotice of GetServerNotice.
struct SClientNetShared : public SClientNetSharedBase<std::string>
{
};

C_ASSERT(FIELD_OFFSET(SClientNetShared, dwFileCount) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SClientNetShared, pCurrentFile) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(FIELD_OFFSET(SClientNetShared, b34) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(SClientNetShared, dw38) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(sizeof(SClientNetShared) == (sizeof(void*) == 8 ? 80 : 0x3C));

// The client's network object (RTTI .?AVCClientNet@@, vftable 0xE1B24C, 33 slots, g_ClientNet
// 0x115E4A8). The framework base has the slots 0..28 (client addresses: Start 0x4C8CA0,
// Shutdown 0x4C91A0, RequestShardList / RequestShardListPing 0x4C9410 / 0x4C9480, Reconnect
// 0x4C94F0, OpenDatagram 0x4C9700, PostConnectDownload / PostCancelDownload 0x4C93A0 /
// 0x4C93D0, AllocMsg 0x4C91D0, ReleaseMsg 0x4C9200, SendMsg 0x4C9220, GetRecvQueue .. GetShared
// 0x4C9630, 0x4C8A50, 0x4C8A60, 0x4C8A70, 0x4C8A80, CreatePeerMsg 0x4C9740, SendToPeer
// 0x4C97A0, SendPeerHello 0x4C9850, GetLocalAddress 0x4C9820, BroadcastToPeers 0x4C9880,
// HelloAllPeers 0x4C9990, GetFileTime / IsFileTime 0x4C8A90 / 0x4C8AB0, GetNotices ..
// IsConnecting 0x4C9640, 0x4C9650, 0x4C9660, 0x4C91C0); the client adds the login of slot 4
// and the slots 29..32.
class CClientNet : public CClientNetBase<CClientNetData, SClientNetShared>
{
public:
    // 0x4C8B20 (dynamic initialiser of g_ClientNet)
    CClientNet();

    // 0x4C9290: 0x6102 {locale, ID, password, shard} to the gateway; remembers the ID (lower
    // case) and the password. byFlag is not used.
    virtual bool Login(const char* pszID, const char* pszPassword, WORD wShardID,
                       BYTE byFlag);                                                // 4

    // 0x4C8B00: the 0x6902 data (+34..+3B), the server notice the client shows on a
    // disconnect.
    virtual void GetServerNotice(SServerNotice* pNotice);                           // 29
    // 0x4C96A0: 0x6323 with the string to the server session (answered by 0xA323). The
    // message is not released.
    virtual int SendStringRequest(const ClientNetString* pstr);                     // 30
    // 0x4C76C0: the title screen selects format 1 (service mode 1) or 4.
    virtual void SetShardListFormat(DWORD dwFormat);                                // 31
    // 0x4C8BF0, scalar deleting 0x4C8BC0
    virtual ~CClientNet();                                                          // 32
};

C_ASSERT(FIELD_OFFSET(CClientNet, m_NetEngine) == (sizeof(void*) == 8 ? 16 : 8));
C_ASSERT(sizeof(CClientNet) == (sizeof(void*) == 8 ? 1512 : 0x3E0));

// 0x115E460
extern SClientNetShared g_ClientNetShared;
// 0x115E4A8
extern CClientNet g_ClientNet;
// 0x115B0C0
extern CClientNet* g_pClientNet;
