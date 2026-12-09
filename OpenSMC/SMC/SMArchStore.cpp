#include "SMArchStore.h"
#include <string.h>

namespace
{
    template <class T>
    void FreePtrVec(std::vector<T*>& vec)
    {
        for (size_t i = 0; i < vec.size(); ++i)
            delete vec[i];
        vec.clear();
    }

    // Reads CertData list: BYTE 0, then (BYTE 1, T)..., terminated by BYTE 2.
    template <class T>
    bool ReadCertDataList(const BYTE* pData, size_t nLen, size_t& pos, std::vector<T>& vecOut)
    {
        vecOut.clear();
        if (pos + 2 > nLen)
            return false;
        BYTE bZero = pData[pos++];
        if (bZero != 0)
            return false;
        BYTE bFlag = pData[pos++];
        while (bFlag == 1)
        {
            if (pos + sizeof(T) + 1 > nLen)
                return false;
            T rec;
            memcpy(&rec, pData + pos, sizeof(T));
            pos += sizeof(T);
            vecOut.push_back(rec);
            bFlag = pData[pos++];
        }
        return bFlag == 2;
    }

    // Reads 0xB002 record list: (BYTE 1, T)..., terminated by BYTE 0.
    template <class T>
    bool ReadB002List(const BYTE* pData, size_t nLen, size_t& pos, std::vector<T*>& vecOut)
    {
        FreePtrVec(vecOut);
        while (pos < nLen)
        {
            BYTE bFlag = pData[pos++];
            if (bFlag == 0)
                return true;
            if (bFlag != 1)
                return false;
            if (pos + sizeof(T) > nLen)
                return false;
            T* pRec = new T;
            memcpy(pRec, pData + pos, sizeof(T));
            pos += sizeof(T);
            vecOut.push_back(pRec);
        }
        return false;
    }
}

CSMArchStore::CSMArchStore()
    : m_bySecurity(0),
      m_byDivisionID(0),
      m_dwUsers(0),
      m_dwDailyVisited(0),
      m_dwTotalVisited(0)
{
}

CSMArchStore::~CSMArchStore()
{
    ClearAll();
}

void CSMArchStore::ClearAll()
{
    m_bySecurity = 0;
    m_byDivisionID = 0;
    m_dwUsers = 0;
    m_dwDailyVisited = 0;
    m_dwTotalVisited = 0;

    m_groups.clear();
    m_settings.clear();
    m_groupIPs.clear();

    FreePtrVec(m_modules);
    FreePtrVec(m_contents);
    FreePtrVec(m_divisions);
    FreePtrVec(m_farms);
    FreePtrVec(m_farmContents);
    FreePtrVec(m_shards);
    FreePtrVec(m_machines);
    FreePtrVec(m_bodies);
    FreePtrVec(m_cords);

    m_listModules.clear();
    m_listContents.clear();
    m_listDivisions.clear();
    m_listFarms.clear();
    m_listFarmContents.clear();
    m_listShards.clear();
    m_listMachines.clear();
    m_listBodies.clear();
    m_listCords.clear();

    m_mapShardServiceType.clear();
    m_mapShardUsers.clear();
    m_mapPingMs.clear();
    m_mapMachinePerf.clear();
    m_mapDivisionStats.clear();
    m_mapShardStats.clear();
}

void CSMArchStore::RebuildLists()
{
    m_listModules.assign(m_modules.begin(), m_modules.end());
    m_listContents.assign(m_contents.begin(), m_contents.end());
    m_listDivisions.assign(m_divisions.begin(), m_divisions.end());
    m_listFarms.assign(m_farms.begin(), m_farms.end());
    m_listFarmContents.assign(m_farmContents.begin(), m_farmContents.end());
    m_listShards.assign(m_shards.begin(), m_shards.end());
    m_listMachines.assign(m_machines.begin(), m_machines.end());
    m_listBodies.assign(m_bodies.begin(), m_bodies.end());
    m_listCords.assign(m_cords.begin(), m_cords.end());
}

bool CSMArchStore::ParseB001(const BYTE* pData, size_t nLen, BYTE& outError)
{
    outError = 0;
    if (!pData || nLen < 1)
        return false;

    if (pData[0] == 2)
    {
        outError = (nLen >= 2) ? pData[1] : 0;
        return false;
    }
    if (pData[0] != 1 || nLen < 3)
        return false;

    m_bySecurity = pData[1];
    m_byDivisionID = pData[2];

    size_t pos = 3;
    ReadCertDataList(pData, nLen, pos, m_groups);
    ReadCertDataList(pData, nLen, pos, m_settings);
    ReadCertDataList(pData, nLen, pos, m_groupIPs);
    return true;
}

bool CSMArchStore::ParseB002(const BYTE* pData, size_t nLen)
{
    if (!pData || nLen == 0)
        return false;

    m_mapShardServiceType.clear();
    m_mapShardUsers.clear();
    m_mapPingMs.clear();
    m_mapMachinePerf.clear();

    size_t pos = 0;
    if (!ReadB002List(pData, nLen, pos, m_modules))      return false;
    if (!ReadB002List(pData, nLen, pos, m_contents))     return false;
    if (!ReadB002List(pData, nLen, pos, m_divisions))    return false;
    if (!ReadB002List(pData, nLen, pos, m_farms))        return false;
    if (!ReadB002List(pData, nLen, pos, m_farmContents)) return false;
    if (!ReadB002List(pData, nLen, pos, m_shards))       return false;
    if (!ReadB002List(pData, nLen, pos, m_machines))     return false;
    if (!ReadB002List(pData, nLen, pos, m_bodies))       return false;
    if (!ReadB002List(pData, nLen, pos, m_cords))        return false;

    // Resolve local pointers cleanly (do not trust server heap pointers over wire).
    for (size_t i = 0; i < m_farmContents.size(); ++i)
        m_farmContents[i]->pFarm = const_cast<CERT_FARM*>(FindFarm(m_farmContents[i]->byFarmID));

    for (size_t i = 0; i < m_shards.size(); ++i)
        m_shards[i]->pFarm = const_cast<CERT_FARM*>(FindFarm(m_shards[i]->byFarmID));

    const CERT_MODULE* pModGM = FindModuleByName("GlobalManager");
    const CERT_MODULE* pModMM = FindModuleByName("MachineManager");

    for (size_t i = 0; i < m_bodies.size(); ++i)
    {
        SERVER_BODY* p = m_bodies[i];
        p->pModule   = const_cast<CERT_MODULE*>(FindModuleById(p->byModuleID));
        p->pMachine  = const_cast<CERT_MACHINE*>(FindMachine(p->dwMachineID));
        p->pDivision = const_cast<CERT_DIVISION*>(FindDivision(p->byDivisionID));
        p->pFarm     = const_cast<CERT_FARM*>(FindFarm(p->byFarmID));
        p->pShard    = const_cast<CERT_SHARD*>(FindShard(p->wShardID));

        if (p->byDivisionID && !p->byFarmID && !p->wShardID && pModGM && p->pModule == pModGM && p->pDivision)
            p->pDivision->wGlobalManagerID = p->wID;
        if (pModMM && p->pModule == pModMM && p->pMachine)
            p->pMachine->wMachineManagerID = p->wID;
    }

    for (size_t i = 0; i < m_cords.size(); ++i)
        m_cords[i]->dwSessionID = 0;

    RebuildLists();
    return true;
}

void CSMArchStore::ApplyPacket(WORD wOpcode, const BYTE* pData, WORD wSize)
{
    if (!pData || wSize == 0)
        return;

    size_t pos = 0;
    if (wOpcode == 0x2005)
    {
        BYTE bFlags = pData[pos++];
        if (bFlags & 1)
        {
            if (pos + 2 <= wSize)
            {
                pos++; // initial BYTE 0
                BYTE bMark = pData[pos++];
                while (bMark == 1 && pos + 6 <= wSize)
                {
                    WORD wBodyID = 0;
                    int nState = 0;
                    memcpy(&wBodyID, pData + pos, 2); pos += 2;
                    memcpy(&nState, pData + pos, 4);  pos += 4;
                    SERVER_BODY* pBody = const_cast<SERVER_BODY*>(FindBody(wBodyID));
                    if (pBody)
                        pBody->nState = nState;
                    if (pos >= wSize) break;
                    bMark = pData[pos++];
                }
            }
        }
        if (bFlags & 2)
        {
            if (pos + 2 <= wSize)
            {
                pos++; // initial BYTE 0
                BYTE bMark = pData[pos++];
                while (bMark == 1 && pos + 8 <= wSize)
                {
                    DWORD dwCordID = 0;
                    DWORD dwStatus = 0;
                    memcpy(&dwCordID, pData + pos, 4); pos += 4;
                    memcpy(&dwStatus, pData + pos, 4); pos += 4;
                    SERVER_CORD* pCord = const_cast<SERVER_CORD*>(FindCord(dwCordID));
                    if (pCord)
                        pCord->dwStatus = dwStatus;
                    if (pos >= wSize) break;
                    bMark = pData[pos++];
                }
            }
        }
    }
    else if (wOpcode == 0xB005)
    {
        if (wSize >= 7 && pData[0] == 1)
        {
            WORD wBodyID = 0;
            DWORD dwMs = 0;
            memcpy(&wBodyID, pData + 1, 2);
            memcpy(&dwMs, pData + 3, 4);
            m_mapPingMs[wBodyID] = dwMs;
        }
    }
    else if (wOpcode == 0xB009)
    {
        if (wSize >= 35 && pData[0] == 1)
        {
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 1, 2);
            sMachinePerfStats stats = { 0 };
            stats.dwBodyID = wBodyID;
            memcpy(&stats.lCpuValue, pData + 3,  4);
            memcpy(&stats.lCpuMin,   pData + 7,  4);
            memcpy(&stats.lCpuMax,   pData + 11, 4);
            memcpy(&stats.lCpuMean,  pData + 15, 4);
            memcpy(&stats.lMemValue, pData + 19, 4);
            memcpy(&stats.lMemMin,   pData + 23, 4);
            memcpy(&stats.lMemMax,   pData + 27, 4);
            memcpy(&stats.lMemMean,  pData + 31, 4);
            stats.bValid = true;
            m_mapMachinePerf[wBodyID] = stats;
        }
    }
    else if (wOpcode == 0xB010)
    {
        if (wSize >= 4 && pData[0] == 1)
        {
            WORD wShardID = 0;
            memcpy(&wShardID, pData + 1, 2);
            BYTE byType = pData[3];
            CERT_SHARD* pShard = const_cast<CERT_SHARD*>(FindShard(wShardID));
            if (pShard)
            {
                if (byType == 0 && wSize >= 6)
                {
                    WORD wLen = 0;
                    memcpy(&wLen, pData + 4, 2);
                    if (6 + wLen <= wSize)
                    {
                        size_t nCopy = (wLen < 31) ? wLen : 31;
                        char* pszName = (char*)pShard->ab3 + 1;
                        memcpy(pszName, pData + 6, nCopy);
                        pszName[nCopy] = '\0';
                    }
                }
                else if (byType != 0 && wSize >= 6)
                {
                    WORD wMaxUser = 0;
                    memcpy(&wMaxUser, pData + 4, 2);
                    pShard->w548 = wMaxUser;
                }
            }
        }
    }
    else if (wOpcode == 0xB011)
    {
        if (wSize >= 4 && pData[0] == 1)
        {
            WORD wShardID = 0;
            memcpy(&wShardID, pData + 1, 2);
            m_mapShardServiceType[wShardID] = pData[3];
        }
    }
    else if (wOpcode == 0xB012)
    {
        if (wSize >= 2 && pData[0] == 1)
        {
            pos = 1;
            while (pos < wSize)
            {
                BYTE bFlag = pData[pos++];
                if (bFlag == 0)
                    break;
                if (bFlag != 1 || pos + 3 > wSize)
                    break;
                WORD wShardID = 0;
                memcpy(&wShardID, pData + pos, 2); pos += 2;
                BYTE byType = pData[pos++];
                m_mapShardServiceType[wShardID] = byType;
            }
        }
    }
    else if (wOpcode == 0xB204)
    {
        if (wSize >= 14)
        {
            pos = 1; // division byte
            memcpy(&m_dwUsers,        pData + pos, 4); pos += 4;
            memcpy(&m_dwDailyVisited, pData + pos, 4); pos += 4;
            memcpy(&m_dwTotalVisited, pData + pos, 4); pos += 4;
            BYTE byCount = pData[pos++];
            for (BYTE i = 0; i < byCount && pos + 4 <= wSize; ++i)
            {
                WORD wShardID = 0;
                WORD wCurUsers = 0;
                memcpy(&wShardID, pData + pos, 2);  pos += 2;
                memcpy(&wCurUsers, pData + pos, 2); pos += 2;
                m_mapShardUsers[wShardID] = wCurUsers;
                CERT_SHARD* pShard = const_cast<CERT_SHARD*>(FindShard(wShardID));
                if (pShard)
                    pShard->w557 = wCurUsers;
            }
        }
    }
}

bool CSMArchStore::HasSettingDefined(const char* pszSettingName) const
{
    if (!pszSettingName)
        return false;
    for (size_t i = 0; i < m_settings.size(); ++i)
    {
        if (_stricmp(m_settings[i].szName, pszSettingName) == 0)
            return true;
    }
    return false;
}

bool CSMArchStore::HasSecuritySettingId(BYTE byGroupID, DWORD dwSettingID) const
{
    for (size_t i = 0; i < m_groupIPs.size(); ++i)
    {
        if (m_groupIPs[i].byGroupID == byGroupID && m_groupIPs[i].dwIP == dwSettingID)
            return true;
    }
    return false;
}

bool CSMArchStore::HasSecuritySetting(const char* pszSettingName) const
{
    if (!pszSettingName)
        return false;

    DWORD dwSettingVal = 0;
    bool bFoundSetting = false;
    for (size_t i = 0; i < m_settings.size(); ++i)
    {
        if (_stricmp(m_settings[i].szName, pszSettingName) == 0)
        {
            dwSettingVal = m_settings[i].dwValue;
            bFoundSetting = true;
            break;
        }
    }
    if (!bFoundSetting)
        return false;

    return HasSecuritySettingId(m_bySecurity, dwSettingVal);
}

const CERT_MODULE* CSMArchStore::GetModuleAt(size_t index) const
{
    return (index < m_modules.size()) ? m_modules[index] : NULL;
}

CERT_MODULE* CSMArchStore::FindModuleById(BYTE byID) const
{
    for (size_t i = 0; i < m_modules.size(); ++i)
        if (m_modules[i]->byID == byID)
            return m_modules[i];
    return NULL;
}

CERT_MODULE* CSMArchStore::FindModuleByName(const char* pszName) const
{
    if (!pszName)
        return NULL;
    for (size_t i = 0; i < m_modules.size(); ++i)
        if (_stricmp(m_modules[i]->szName, pszName) == 0)
            return m_modules[i];
    return NULL;
}

const CERT_DIVISION* CSMArchStore::GetDivisionAt(size_t index) const
{
    return (index < m_divisions.size()) ? m_divisions[index] : NULL;
}

CERT_DIVISION* CSMArchStore::FindDivision(BYTE byID) const
{
    for (size_t i = 0; i < m_divisions.size(); ++i)
        if (m_divisions[i]->byID == byID)
            return m_divisions[i];
    return NULL;
}

const CERT_FARM* CSMArchStore::GetFarmAt(size_t index) const
{
    return (index < m_farms.size()) ? m_farms[index] : NULL;
}

const CERT_FARM* CSMArchStore::FindFarm(BYTE byID) const
{
    for (size_t i = 0; i < m_farms.size(); ++i)
        if (m_farms[i]->byID == byID)
            return m_farms[i];
    return NULL;
}

const CERT_SHARD* CSMArchStore::GetShardAt(size_t index) const
{
    return (index < m_shards.size()) ? m_shards[index] : NULL;
}

CERT_SHARD* CSMArchStore::FindShard(WORD wShardID) const
{
    for (size_t i = 0; i < m_shards.size(); ++i)
        if (m_shards[i]->wID == wShardID)
            return m_shards[i];
    return NULL;
}

BYTE CSMArchStore::GetShardServiceType(WORD wShardID) const
{
    std::map<WORD, BYTE>::const_iterator it = m_mapShardServiceType.find(wShardID);
    return (it != m_mapShardServiceType.end()) ? it->second : 1;
}

void CSMArchStore::SetShardServiceType(WORD wShardID, BYTE byType)
{
    m_mapShardServiceType[wShardID] = byType;
}

DWORD CSMArchStore::GetShardUserCount(WORD wShardID) const
{
    std::map<WORD, DWORD>::const_iterator it = m_mapShardUsers.find(wShardID);
    if (it != m_mapShardUsers.end())
        return it->second;
    const CERT_SHARD* pShard = FindShard(wShardID);
    return pShard ? pShard->w557 : 0;
}

const CERT_MACHINE* CSMArchStore::GetMachineAt(size_t index) const
{
    return (index < m_machines.size()) ? m_machines[index] : NULL;
}

CERT_MACHINE* CSMArchStore::FindMachine(DWORD dwMachineID) const
{
    for (size_t i = 0; i < m_machines.size(); ++i)
        if (m_machines[i]->dwID == dwMachineID)
            return m_machines[i];
    return NULL;
}

const SERVER_BODY* CSMArchStore::GetBodyAt(size_t index) const
{
    return (index < m_bodies.size()) ? m_bodies[index] : NULL;
}

SERVER_BODY* CSMArchStore::FindBody(WORD wBodyID) const
{
    for (size_t i = 0; i < m_bodies.size(); ++i)
        if (m_bodies[i]->wID == wBodyID)
            return m_bodies[i];
    return NULL;
}

DWORD CSMArchStore::GetBodyPing(WORD wBodyID) const
{
    std::map<WORD, DWORD>::const_iterator it = m_mapPingMs.find(wBodyID);
    return (it != m_mapPingMs.end()) ? it->second : 0xFFFFFFFF;
}

sDivisionStats* CSMArchStore::GetDivisionStatsPtr(BYTE byDivisionID) const
{
    sDivisionStats& st = m_mapDivisionStats[byDivisionID];
    st.dwUsers = m_dwUsers;
    st.dwDailyVisited = m_dwDailyVisited;
    st.dwTotalVisited = m_dwTotalVisited;
    return &st;
}

sShardStats* CSMArchStore::GetShardStatsPtr(WORD wShardID) const
{
    sShardStats& st = m_mapShardStats[wShardID];
    st.wShardID = wShardID;
    st.dwUsers = GetShardUserCount(wShardID);
    st.byServiceType = GetShardServiceType(wShardID);
    return &st;
}

sMachinePerfStats* CSMArchStore::GetMachinePerfPtr(DWORD dwMachineID) const
{
    std::map<WORD, sMachinePerfStats>::const_iterator it = m_mapMachinePerf.find((WORD)dwMachineID);
    return (it != m_mapMachinePerf.end()) ? const_cast<sMachinePerfStats*>(&it->second) : NULL;
}

bool CSMArchStore::GetMachinePerf(WORD wBodyID, sMachinePerfStats& outStats) const
{
    std::map<WORD, sMachinePerfStats>::const_iterator it = m_mapMachinePerf.find(wBodyID);
    if (it == m_mapMachinePerf.end())
        return false;
    outStats = it->second;
    return true;
}

void CSMArchStore::CollectCordsForBody(WORD wBodyID, ServerCordList* pOutList) const
{
    if (!pOutList)
        return;
    pOutList->clear();
    for (size_t i = 0; i < m_cords.size(); ++i)
    {
        SERVER_CORD* pCord = m_cords[i];
        if (pCord->wFromID == wBodyID || pCord->wToID == wBodyID)
            pOutList->push_back(pCord);
    }
}

void CSMArchStore::CountCordsForBody(WORD* pwBodyID, DWORD* pnTotal, DWORD* pnConnected, DWORD* pnDisconnected) const
{
    DWORD nTotal = 0;
    DWORD nConnected = 0;
    DWORD nDisconnected = 0;
    WORD wBodyID = pwBodyID ? *pwBodyID : 0;
    for (size_t i = 0; i < m_cords.size(); ++i)
    {
        const SERVER_CORD* pCord = m_cords[i];
        if (pCord->wFromID == wBodyID || pCord->wToID == wBodyID)
        {
            ++nTotal;
            if (pCord->dwStatus == 0 || pCord->dwStatus == 5)
                ++nDisconnected;
            else
                ++nConnected;
        }
    }
    if (pnTotal)        *pnTotal = nTotal;
    if (pnConnected)    *pnConnected = nConnected;
    if (pnDisconnected) *pnDisconnected = nDisconnected;
}

void CSMArchStore::CountCordsForBody(WORD wBodyID, DWORD* pnTotal, DWORD* pnConnected) const
{
    CountCordsForBody(&wBodyID, pnTotal, pnConnected, NULL);
}

bool CSMArchStore::IsDivisionOnline(BYTE byID) const
{
    for (size_t i = 0; i < m_bodies.size(); ++i)
    {
        const SERVER_BODY* pBody = m_bodies[i];
        if (pBody->byDivisionID != byID || pBody->wShardID != 0)
            continue;
        if (pBody->pModule &&
            (_stricmp(pBody->pModule->szName, "MachineManager") == 0 ||
             _stricmp(pBody->pModule->szName, "Certification") == 0))
            continue;
        if (pBody->nState != 5)
            return false;
    }
    return true;
}

bool CSMArchStore::IsShardOnline(WORD wShardID) const
{
    for (size_t i = 0; i < m_bodies.size(); ++i)
    {
        const SERVER_BODY* pBody = m_bodies[i];
        if (pBody->wShardID == wShardID && pBody->nState != 5)
            return false;
    }
    return true;
}

const SERVER_CORD* CSMArchStore::GetCordAt(size_t index) const
{
    return (index < m_cords.size()) ? m_cords[index] : NULL;
}

SERVER_CORD* CSMArchStore::FindCord(DWORD dwCordID) const
{
    for (size_t i = 0; i < m_cords.size(); ++i)
        if (m_cords[i]->dwID == dwCordID)
            return m_cords[i];
    return NULL;
}

void CSMArchStore::GetDivisionStats(DWORD* pdwUsers, DWORD* pdwDaily, DWORD* pdwTotal) const
{
    if (pdwUsers) *pdwUsers = m_dwUsers;
    if (pdwDaily) *pdwDaily = m_dwDailyVisited;
    if (pdwTotal) *pdwTotal = m_dwTotalVisited;
}
