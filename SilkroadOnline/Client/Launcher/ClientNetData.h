#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/PoolStl.h"
#include "Common/Framework/ClientNetDataBase.h"
#include "Common/Framework/PeerTable.h"

// A farm of the shard list of 0xA101 (0x20 bytes). The generated destructor is 0x4020b0.
struct CLIENT_FARM : public SClientFarmBase<LString>
{
};

// A shard of the shard list of 0xA101 (0x28 bytes).
struct CLIENT_SHARD
{
    CLIENT_SHARD()
    {
        wID = 0;
        wCurUsers = 0;
        wMaxUsers = 0;
        byStatus = 0;
        byFarmID = 0;
    }

    WORD        wID;                    // +0
    LString     strName;                // +4
    WORD        wCurUsers;              // +20
    WORD        wMaxUsers;              // +22
    BYTE        byStatus;               // +24
    BYTE        byFarmID;               // +25 only sent in the list formats 1 and 4
};

// A notice of 0xA104 (0x48 bytes). The generated destructor is 0x402010.
struct CLIENT_NOTICE : public SClientNoticeBase<LString>
{
};

// The framework part of the state, with the launcher's locked pool (CPoolAllocator, as LString).
typedef CClientNetDataBase<CPoolAllocator, CLIENT_FARM, CLIENT_SHARD, CLIENT_NOTICE>
    CLauncherNetDataBase;

typedef CLauncherNetDataBase::PatchFileList ClientPatchFileList;
typedef CLauncherNetDataBase::FarmList ClientFarmList;
typedef CLauncherNetDataBase::ShardList ClientShardList;
typedef CLauncherNetDataBase::NoticeVector ClientNoticeVector;

// State of the launcher's connection (0x2A0 bytes, g_pClientNetData), created by the CClientNet
// constructor: the framework part (+0..+0x208), then the login flag and the peer state. Fields
// the constructor leaves alone are marked.
class CClientNetData : public CLauncherNetDataBase
{
public:
    // 0x4016a0
    CClientNetData();
    // 0x4018c0: deletes the pair table, then (framework part) the entries of the containers.
    ~CClientNetData();

public:
    BYTE                    m_byLoginFlag;      // +208 not initialised
    sockaddr_in             m_ServerAddr;       // +20C datagram address of slot 0
    DWORD                   m_dw21C;            // +21C
    DWORD                   m_dwLocalIP;        // +220
    LString                 m_strLocalHostName; // +224
    WORD                    m_wPeerParam;       // +240 from 0x2012
    BYTE                    m_bySelfSlot;       // +242
    PEER_PAIR_TABLE*        m_pPairTable;       // +244
    CPeerTable              m_PeerTable;        // +248
};

// 0x4cb9f4
extern CClientNetData* g_pClientNetData;
