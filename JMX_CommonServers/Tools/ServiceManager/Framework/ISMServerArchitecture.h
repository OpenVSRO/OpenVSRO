#pragma once

#include <windows.h>

#include "ServerFramework/CertData.h"
#include "ServerFramework/ServerBody.h"

// Public plugin contract of the service manager console (see ISMNet.h): the server architecture
// of the console's division as the division manager sent it at login (0xB002, the record lists
// of the certification architecture) plus the security data of the login answer (0xB001) and the
// runtime state the console and the plugins keep per body, division, shard and machine.
//
// The record types and list typedefs are the servers' (ServerFramework/ServerBody.h,
// ServerFramework/CertData.h): the console receives the same packed records. The lists are
// std::list<T*> as in the servers; the plugins walk them directly (slots 11..22, 31), so their
// layout (VC++ 2005, 12 bytes) is part of the contract.

#pragma pack(push, 4)

// Response time of a body (value of the console's map by body ID, 8 bytes, allocated zeroed up
// to +6 when the architecture is built). ServerControl pings the bodies (0x7005) and keeps the
// result here: "Faculty [%d] : %d ms" with wPending and dwResponseTime.
struct SM_SERVER_FACULTY
{
    DWORD   dwResponseTime;     // +0  ms of the last answer
    WORD    wPending;           // +4  pings without answer
    WORD    w6;                 // +6  not initialised
};

// Runtime state of a division (0x10 bytes, allocated zeroed). The console fills it from the
// division manager's user count answer (0xB204) and UpdateDivisionRunningState.
struct SM_DIVISION_STATUS
{
    DWORD   dwUserCount;        // +0  0xB204
    DWORD   bAllRunning;        // +4  every division body (no shard, MachineManager or
                                //     Certification) in state SM_BODY_STATE_RUNNING
    DWORD   dwDailyVisitors;    // +8  0xB204
    DWORD   dwTotalVisitors;    // +C  0xB204
};

// Runtime state of a shard (0x14 bytes, allocated zeroed).
struct SM_SHARD_STATUS
{
    DWORD   dwUserCount;        // +0  0xB204 (WORD per shard)
    DWORD   dw4;                // +4  not written by the console
    DWORD   dw8;                // +8  not written by the console
    DWORD   dwC;                // +C  not written by the console
    DWORD   bAllRunning;        // +10 every body of the shard in state SM_BODY_STATE_RUNNING
};

// Runtime state of a machine (0x20 bytes, allocated zeroed); only the plugins write it
// (ServerControl reads the MachineManager's figures into it).
struct SM_MACHINE_STATUS
{
    DWORD   adw[8];             // +0
};

#pragma pack(pop)

enum
{
    // SERVER_BODY::nState the console's running checks compare with (ServerControl draws such
    // bodies as running and shows their response time and cords).
    SM_BODY_STATE_RUNNING       = 5,
    // SERVER_CORD::dwStatus values counted as down by CountServerCords (with 0).
    SM_CORD_STATUS_DOWN         = 5,
    // Shard service types (GetShardServiceType): ServerControl's "Operating", "Examine",
    // "Hidden". A shard without an entry is "Examine".
    SM_SHARD_SERVICE_OPERATING  = 0,
    SM_SHARD_SERVICE_EXAMINE    = 1,
    SM_SHARD_SERVICE_HIDDEN     = 2,
};

// The console's CServerArchitecture (vftable 0x495044, 35 slots, no destructor) is the only
// implementation; plugins get it as sPluginCreateInfo::pArch.
//
// Use by the original plugins (Hex-Rays, see the INFORME of S1): slots 0, 1, 3, 4, 6, 7, 8, 9,
// 11, 15..18, 20..22, 26..29, 31..33.
struct __declspec(novtable) ISMServerArchitecture
{
    // 0x407880: the module of that name (compared in lower case), NULL if none.
    virtual CERT_MODULE* FindModuleByName(const char* pszName) = 0;                // 0
    // 0x407820
    virtual CERT_MODULE* FindModuleByID(BYTE byModuleID) = 0;                      // 1
    // 0x4079E0
    virtual CERT_MACHINE* FindMachine(DWORD dwMachineID) = 0;                      // 2
    // 0x407A40
    virtual SERVER_BODY* FindServerBody(WORD wBodyID) = 0;                         // 3
    // 0x407AA0
    virtual SM_SERVER_FACULTY* GetServerFaculty(WORD wBodyID) = 0;                 // 4
    // 0x407B00
    virtual SERVER_CORD* FindServerCord(DWORD dwCordID) = 0;                       // 5
    // 0x4080B0
    virtual SM_DIVISION_STATUS* GetDivisionStatus(BYTE byDivisionID) = 0;          // 6
    // 0x408110
    virtual SM_SHARD_STATUS* GetShardStatus(WORD wShardID) = 0;                    // 7
    // 0x408610
    virtual SM_MACHINE_STATUS* GetMachineStatus(DWORD dwMachineID) = 0;            // 8
    // 0x408670
    virtual CERT_SHARD* FindShard(WORD wShardID) = 0;                              // 9
    // 0x4086D0
    virtual CERT_CONTENT* FindContent(BYTE byContentID) = 0;                       // 10

    // 0x404E40..0x404EF0: the record lists (they own their records).
    virtual CertModuleList* GetModuleList() = 0;                                   // 11
    virtual CertContentList* GetContentList() = 0;                                 // 12
    virtual CertDivisionList* GetDivisionList() = 0;                               // 13
    virtual CertFarmList* GetFarmList() = 0;                                       // 14
    virtual CertFarmContentList* GetFarmContentList() = 0;                         // 15
    virtual CertShardList* GetShardList() = 0;                                     // 16
    virtual CertMachineList* GetMachineList() = 0;                                 // 17
    virtual ServerBodyList* GetServerBodyList() = 0;                               // 18
    virtual ServerCordList* GetServerCordList() = 0;                               // 19
    // Security data of the login answer: the security descriptions (dwValue is the ID), the
    // security groups and the group assignments (byGroupID, dwIP is the description ID).
    virtual CertDataSettingList* GetSecurityDescList() = 0;                        // 20
    virtual CertDataGroupList* GetSecurityGroupList() = 0;                         // 21
    virtual CertDataGroupIPList* GetSecurityGroupAssignList() = 0;                 // 22

    // 0x408170: UpdateDivisionRunningState and UpdateShardRunningState.
    virtual void UpdateRunningState() = 0;                                         // 23
    // 0x408190 / 0x408300: SM_DIVISION_STATUS::bAllRunning / SM_SHARD_STATUS::bAllRunning.
    virtual void UpdateDivisionRunningState() = 0;                                 // 24
    virtual void UpdateShardRunningState() = 0;                                    // 25
    // 0x4084E0: cords that end at the body; those with status 0 or SM_CORD_STATUS_DOWN count
    // as down, the others as up.
    virtual void CountServerCords(const WORD* pwBodyID, DWORD* pnCords, DWORD* pnUp,
                                  DWORD* pnDown) = 0;                              // 26
    // 0x408760: whether the security group has the description.
    virtual bool IsSecurityGroupAllowed(BYTE byGroupID, DWORD dwDescID) = 0;       // 27
    // 0x408730: whether the logged-in user's security group has the description of that name
    // (case-insensitive); false for an unknown name. "SMC_Plugin_<name>" decides whether the
    // console loads a plugin.
    virtual bool HasPermission(const char* pszSecurityDesc) = 0;                   // 28
    // 0x408880
    virtual CERT_DATA_GROUP* FindSecurityGroup(BYTE byGroupID) = 0;                // 29
    // 0x404F00 / 0x404F10: the division of the login answer and the contents of its first
    // farm.
    virtual CERT_DIVISION* GetCurrentDivision() = 0;                               // 30
    virtual CertContentList* GetCurrentContentList() = 0;                          // 31
    // 0x408940 / 0x4089A0: SM_SHARD_SERVICE_* of the shard.
    virtual BYTE GetShardServiceType(WORD wShardID) = 0;                           // 32
    virtual void SetShardServiceType(WORD wShardID, BYTE byType) = 0;              // 33
    // 0x408410: empties pList and appends every cord that ends at the body.
    virtual void CollectServerCords(WORD wBodyID, ServerCordList* pList) = 0;      // 34
};
