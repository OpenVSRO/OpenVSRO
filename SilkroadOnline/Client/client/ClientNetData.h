#pragma once

#include <winsock2.h>
#include <windows.h>

#include <memory>
#include <string>

#include "Common/Framework/ClientNetDataBase.h"
#include "Common/Framework/PeerTable.h"
#include "client/SShardInfo.h"

// The client network object's strings and containers are plain std::string / std::list /
// std::vector / std::map (in the original their std::allocator is the client's locked pool).
typedef std::string ClientNetString;

// A farm of the shard list of 0xA101 (0x20 bytes).
struct SClientFarm : public SClientFarmBase<std::string>
{
};

// A notice of 0xA104 (0x48 bytes).
struct SClientNotice : public SClientNoticeBase<std::string>
{
};

// The framework part of the state; the shards are SShardInfo.
typedef CClientNetDataBase<std::allocator, SClientFarm, SShardInfo, SClientNotice>
    CClientNetDataBaseClient;

typedef CClientNetDataBaseClient::PatchFileList ClientPatchFileList;
typedef CClientNetDataBaseClient::FarmList ClientFarmList;
typedef CClientNetDataBaseClient::ShardList ClientShardList;
typedef CClientNetDataBaseClient::NoticeVector ClientNoticeVector;

// State of the client's connection (0x29C bytes, g_pClientNetData 0x115B0BC), created by the
// CClientNet constructor: the framework part (+0..+0x208), then the peer state (there is no
// login flag byte in front of it). Fields the constructor leaves alone are marked.
class CClientNetData : public CClientNetDataBaseClient
{
public:
    // 0x4C7E20
    CClientNetData();
    // 0x4C8040: deletes the pair table, then (framework part) the entries of the containers.
    ~CClientNetData();

public:
    sockaddr_in             m_ServerAddr;       // +208 datagram address of slot 0
    DWORD                   m_dw21C;            // +218
    DWORD                   m_dwLocalIP;        // +21C
    ClientNetString         m_strLocalHostName; // +220
    WORD                    m_wPeerParam;       // +23C from 0x2012
    BYTE                    m_bySelfSlot;       // +23E
    PEER_PAIR_TABLE*        m_pPairTable;       // +240
    CPeerTable              m_PeerTable;        // +244
};

// 0x115B0BC
extern CClientNetData* g_pClientNetData;
