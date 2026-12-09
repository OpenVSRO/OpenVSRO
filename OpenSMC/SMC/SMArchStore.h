#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>
#include <list>
#include <map>
#include "../include/SMArch.h"

class CSMArchStore : public ISMArchProvider
{
public:
    CSMArchStore();
    virtual ~CSMArchStore();

    void ClearAll();
    bool ParseB001(const BYTE* pData, size_t nLen, BYTE& outError);
    bool ParseB002(const BYTE* pData, size_t nLen);
    void ApplyPacket(WORD wOpcode, const BYTE* pData, WORD wSize);

    // ISMArchProvider original slots (+0x00 .. +0x88)
    virtual CERT_MODULE*   FindModuleByName(const char* pszName) const;
    virtual CERT_MODULE*   FindModuleById(BYTE byID) const;
    virtual CERT_MACHINE*  FindMachine(DWORD dwMachineID) const;
    virtual SERVER_BODY*   FindBody(WORD wBodyID) const;
    virtual DWORD          GetBodyPing(WORD wBodyID) const;
    virtual SERVER_CORD*   FindCord(DWORD dwCordID) const;
    virtual sDivisionStats* GetDivisionStatsPtr(BYTE byDivisionID) const;
    virtual sShardStats*   GetShardStatsPtr(WORD wShardID) const;
    virtual sMachinePerfStats* GetMachinePerfPtr(DWORD dwMachineID) const;
    virtual CERT_SHARD*    FindShard(WORD wShardID) const;
    virtual CERT_DIVISION* FindDivision(BYTE byID) const;

    virtual const CertModuleList*      GetModuleList() const      { return &m_listModules; }
    virtual const CertContentList*     GetContentList() const     { return &m_listContents; }
    virtual const CertDivisionList*    GetDivisionList() const    { return &m_listDivisions; }
    virtual const CertFarmList*        GetFarmList() const        { return &m_listFarms; }
    virtual const CertFarmContentList* GetFarmContentList() const { return &m_listFarmContents; }
    virtual const CertShardList*       GetShardList() const       { return &m_listShards; }
    virtual const CertMachineList*     GetMachineList() const     { return &m_listMachines; }
    virtual const ServerBodyList*      GetBodyList() const        { return &m_listBodies; }
    virtual const ServerCordList*      GetCordList() const        { return &m_listCords; }
    virtual const void*                GetGroupList() const       { return &m_groups; }
    virtual const void*                GetSettingList() const     { return &m_settings; }
    virtual const void*                GetGroupIPList() const     { return &m_groupIPs; }

    virtual void           Reserved5C() const {}
    virtual void           Reserved60() const {}
    virtual void           Reserved64() const {}
    virtual void           CountCordsForBody(WORD* pwBodyID, DWORD* pnTotal, DWORD* pnConnected, DWORD* pnDisconnected) const;
    virtual bool           HasSecuritySettingId(BYTE byGroupID, DWORD dwSettingID) const;
    virtual bool           HasSecuritySetting(const char* pszSettingName) const;
    virtual void           Reserved74() const {}
    virtual BYTE           GetSecurityLevel() const { return m_bySecurity; }
    virtual const void*    GetUnknown7C() const     { return NULL; }
    virtual BYTE           GetShardServiceType(WORD wShardID) const;
    virtual void           SetShardServiceType(WORD wShardID, BYTE byType);
    virtual void           CollectCordsForBody(WORD wBodyID, ServerCordList* pOutList) const;

    // Appended OpenSMC helpers (+0x8C .. +0x9C)
    virtual DWORD          GetShardUserCount(WORD wShardID) const;
    virtual BYTE           GetDivisionID() const { return m_byDivisionID; }
    virtual bool           IsDivisionOnline(BYTE byID) const;
    virtual bool           IsShardOnline(WORD wShardID) const;
    virtual bool           GetMachinePerf(WORD wBodyID, sMachinePerfStats& outStats) const;
    virtual void           GetDivisionStats(DWORD* pdwUsers, DWORD* pdwDaily, DWORD* pdwTotal) const;

    // Non-virtual convenience accessors
    size_t GetModuleCount() const   { return m_modules.size(); }
    const CERT_MODULE* GetModuleAt(size_t index) const;
    size_t GetDivisionCount() const { return m_divisions.size(); }
    const CERT_DIVISION* GetDivisionAt(size_t index) const;
    size_t GetFarmCount() const     { return m_farms.size(); }
    const CERT_FARM* GetFarmAt(size_t index) const;
    const CERT_FARM* FindFarm(BYTE byID) const;
    size_t GetShardCount() const    { return m_shards.size(); }
    const CERT_SHARD* GetShardAt(size_t index) const;
    size_t GetMachineCount() const  { return m_machines.size(); }
    const CERT_MACHINE* GetMachineAt(size_t index) const;
    size_t GetBodyCount() const     { return m_bodies.size(); }
    const SERVER_BODY* GetBodyAt(size_t index) const;
    size_t GetCordCount() const     { return m_cords.size(); }
    const SERVER_CORD* GetCordAt(size_t index) const;
    void CountCordsForBody(WORD wBodyID, DWORD* pnTotal, DWORD* pnConnected) const;

    bool HasSettingDefined(const char* pszSettingName) const;

private:
    void RebuildLists();

    BYTE m_bySecurity;
    BYTE m_byDivisionID;

    DWORD m_dwUsers;
    DWORD m_dwDailyVisited;
    DWORD m_dwTotalVisited;

    std::vector<CERT_DATA_GROUP>    m_groups;
    std::vector<CERT_DATA_SETTING>  m_settings;
    std::vector<CERT_DATA_GROUP_IP> m_groupIPs;

    std::vector<CERT_MODULE*>       m_modules;
    std::vector<CERT_CONTENT*>      m_contents;
    std::vector<CERT_DIVISION*>     m_divisions;
    std::vector<CERT_FARM*>         m_farms;
    std::vector<CERT_FARM_CONTENT*> m_farmContents;
    std::vector<CERT_SHARD*>        m_shards;
    std::vector<CERT_MACHINE*>      m_machines;
    std::vector<SERVER_BODY*>       m_bodies;
    std::vector<SERVER_CORD*>       m_cords;

    CertModuleList                  m_listModules;
    CertContentList                 m_listContents;
    CertDivisionList                m_listDivisions;
    CertFarmList                    m_listFarms;
    CertFarmContentList             m_listFarmContents;
    CertShardList                   m_listShards;
    CertMachineList                 m_listMachines;
    ServerBodyList                  m_listBodies;
    ServerCordList                  m_listCords;

    std::map<WORD, BYTE>            m_mapShardServiceType;
    std::map<WORD, DWORD>           m_mapShardUsers;
    std::map<WORD, DWORD>           m_mapPingMs;
    std::map<WORD, sMachinePerfStats> m_mapMachinePerf;
    mutable std::map<BYTE, sDivisionStats> m_mapDivisionStats;
    mutable std::map<WORD, sShardStats>    m_mapShardStats;
};
