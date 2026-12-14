#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/CertData.h"

class CMsg;

struct sMachinePerfStats
{
    DWORD dwBodyID;
    LONG  lCpuValue;
    LONG  lCpuMin;
    LONG  lCpuMax;
    LONG  lCpuMean;
    LONG  lMemValue;
    LONG  lMemMin;
    LONG  lMemMax;
    LONG  lMemMean;
    bool  bValid;
};

struct sDivisionStats
{
    DWORD dwUsers;
    DWORD dwDailyVisited;
    DWORD dwTotalVisited;
};

struct sShardStats
{
    WORD  wShardID;
    DWORD dwUsers;
    BYTE  byServiceType;
};

// Binary-compatible with original SMC.exe ISMNet / CSMNet (vftable 0x4951d4).
// Note: no virtual destructor in the original vtable; slots +0x00..+0x28 must match 1:1.
class ISMNet
{
public:
    virtual int   Start() = 0;                                                              // +0x00
    virtual void  Stop() = 0;                                                               // +0x04
    virtual CMsg* AllocMsg(WORD wOpcode) = 0;                                               // +0x08
    virtual void  FreeMsg(CMsg* pMsg) = 0;                                                  // +0x0C
    virtual bool  SendMsg(CMsg* pMsg) = 0;                                                  // +0x10
    virtual bool  RelayMsg(WORD wBodyID, CMsg* pMsg) = 0;                                   // +0x14
    virtual void  SetConnected(bool bConnected) = 0;                                        // +0x18
    virtual bool  IsConnected() const = 0;                                                  // +0x1C
    virtual void  UpdateLastPingTick() = 0;                                                 // +0x20
    virtual DWORD GetLastPingTick() const = 0;                                              // +0x24
    virtual DWORD GetGlobalSessionID() const = 0;                                           // +0x28
    virtual void* GetNetEngine() = 0;                                                       // +0x2C
    virtual void* GetReserved30() = 0;                                                      // +0x30

    // OpenSMC convenience slot (appended after original vtable +0x30)
    virtual bool  SendPacket(WORD wOpcode, const void* pPayload, WORD wSize, bool bEncrypt = false) = 0;
};

typedef ISMNet ISMConnection;

// Binary-compatible with original SMC.exe CServerArchitecture (vftable 0x495044).
// Note: no virtual destructor in the original vtable; slots +0x00..+0x88 must match 1:1.
class ISMArchProvider
{
public:
    virtual CERT_MODULE*   FindModuleByName(const char* pszName) const = 0;                 // +0x00
    virtual CERT_MODULE*   FindModuleById(BYTE byID) const = 0;                             // +0x04
    virtual CERT_MACHINE*  FindMachine(DWORD dwMachineID) const = 0;                        // +0x08
    virtual SERVER_BODY*   FindBody(WORD wBodyID) const = 0;                                // +0x0C
    virtual DWORD          GetBodyPing(WORD wBodyID) const = 0;                             // +0x10
    virtual SERVER_CORD*   FindCord(DWORD dwCordID) const = 0;                              // +0x14
    virtual sDivisionStats* GetDivisionStatsPtr(BYTE byDivisionID) const = 0;               // +0x18
    virtual sShardStats*   GetShardStatsPtr(WORD wShardID) const = 0;                       // +0x1C
    virtual sMachinePerfStats* GetMachinePerfPtr(DWORD dwMachineID) const = 0;              // +0x20
    virtual CERT_SHARD*    FindShard(WORD wShardID) const = 0;                              // +0x24
    virtual CERT_DIVISION* FindDivision(BYTE byID) const = 0;                               // +0x28

    virtual const CertModuleList*      GetModuleList() const = 0;                           // +0x2C
    virtual const CertContentList*     GetContentList() const = 0;                          // +0x30
    virtual const CertDivisionList*    GetDivisionList() const = 0;                         // +0x34
    virtual const CertFarmList*        GetFarmList() const = 0;                             // +0x38
    virtual const CertFarmContentList* GetFarmContentList() const = 0;                      // +0x3C
    virtual const CertShardList*       GetShardList() const = 0;                            // +0x40
    virtual const CertMachineList*     GetMachineList() const = 0;                          // +0x44
    virtual const ServerBodyList*      GetBodyList() const = 0;                             // +0x48
    virtual const ServerCordList*      GetCordList() const = 0;                             // +0x4C
    virtual const void*                GetGroupList() const = 0;                            // +0x50
    virtual const void*                GetSettingList() const = 0;                          // +0x54
    virtual const void*                GetGroupIPList() const = 0;                          // +0x58

    virtual void           Reserved5C() const = 0;                                          // +0x5C
    virtual void           Reserved60() const = 0;                                          // +0x60
    virtual void           Reserved64() const = 0;                                          // +0x64
    virtual void           CountCordsForBody(WORD* pwBodyID, DWORD* pnTotal, DWORD* pnConnected, DWORD* pnDisconnected) const = 0; // +0x68
    virtual bool           HasSecuritySettingId(BYTE byGroupID, DWORD dwSettingID) const = 0; // +0x6C
    virtual bool           HasSecuritySetting(const char* pszSettingName) const = 0;        // +0x70
    virtual void           Reserved74() const = 0;                                          // +0x74
    virtual BYTE           GetSecurityLevel() const = 0;                                    // +0x78
    virtual const void*    GetUnknown7C() const = 0;                                        // +0x7C
    virtual BYTE           GetShardServiceType(WORD wShardID) const = 0;                    // +0x80
    virtual void           SetShardServiceType(WORD wShardID, BYTE byType) = 0;             // +0x84
    virtual void           CollectCordsForBody(WORD wBodyID, ServerCordList* pOutList) const = 0; // +0x88

    // Appended OpenSMC helpers (after +0x88, safe for original plugins)
    virtual DWORD          GetShardUserCount(WORD wShardID) const = 0;                      // OpenSMC helper
    virtual BYTE           GetDivisionID() const = 0;                                       // +0x8C
    virtual bool           IsDivisionOnline(BYTE byID) const = 0;                           // +0x90
    virtual bool           IsShardOnline(WORD wShardID) const = 0;                          // +0x94
    virtual bool           GetMachinePerf(WORD wBodyID, sMachinePerfStats& outStats) const = 0; // +0x98
    virtual void           GetDivisionStats(DWORD* pdwUsers, DWORD* pdwDaily, DWORD* pdwTotal) const = 0; // +0x9C
};
