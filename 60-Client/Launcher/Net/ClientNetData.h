#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/PoolStl.h"
#include "ClientNet/ClientNetDataBase.h"
#include "ClientNet/PeerTable.h"

// A farm of the shard list of 0xA101 (0x20 bytes). The generated destructor is 0x4020b0.
struct CLIENT_FARM : public SClientFarmBase<LString>
{
};

C_ASSERT(sizeof(CLIENT_FARM) == 0x20);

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

C_ASSERT(FIELD_OFFSET(CLIENT_SHARD, wCurUsers) == 0x20);
C_ASSERT(FIELD_OFFSET(CLIENT_SHARD, byFarmID) == 0x25);
C_ASSERT(sizeof(CLIENT_SHARD) == 0x28);

// A notice of 0xA104 (0x48 bytes). The generated destructor is 0x402010.
struct CLIENT_NOTICE : public SClientNoticeBase<LString>
{
};

C_ASSERT(FIELD_OFFSET(CLIENT_NOTICE, Date) == 0x38);
C_ASSERT(sizeof(CLIENT_NOTICE) == 0x48);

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

C_ASSERT(FIELD_OFFSET(CClientNetData, m_dwLoginToken) == 0x38);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strServerHost) == 0x7C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_listPatchFiles) == 0xDC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_FileTransMgr) == 0x104);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strClientPath) == 0x13C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_RecvQueue) == 0x15C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_vecNotices) == 0x1BC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_bUseMsgQueue) == 0x1CC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_byLoginFlag) == 0x208);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_ServerAddr) == 0x20C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strLocalHostName) == 0x224);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_PeerTable) == 0x248);
C_ASSERT(sizeof(CClientNetData) == 0x2A0);

// 0x4cb9f4
extern CClientNetData* g_pClientNetData;
