#include "ServerArchitecture.h"

#include <stdio.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "Tools/ServiceManager/Framework/SMLog.h"

using ServerFramework::CMassiveMsg;

extern sSMCSetting g_SMCSetting;

CServerArchitecture g_ServerArchitecture;
ISMServerArchitecture* g_pServerArchitecture = NULL;

// dword_4ABF80 / dword_4ABF84: peak of the division's user count and the tick of the last line
// of ConcurrentUser_[...].txt.
static DWORD s_dwPeakUserCount = 0;
static DWORD s_dwLastConcurrentUserLogTick = 0;

// (BYTE 1, record)... up to another byte; the records are allocated with their packed size.
template <class T>
static void ReadRecordList(CMassiveMsg* pMassive, std::list<T*>* pList)
{
    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore == 1)
    {
        T* pRecord = new T;
        pMassive->Read(pRecord, sizeof(T));
        pList->push_back(pRecord);
        pMassive->Read(&byMore, 1);
    }
}

template <class T>
static void DeleteRecordList(std::list<T*>* pList)
{
    for (typename std::list<T*>::iterator it = pList->begin(); it != pList->end(); ++it)
        delete *it;
    pList->clear();
}

template <class K, class T>
static void DeleteMapValues(std::map<K, T*>* pMap)
{
    for (typename std::map<K, T*>::iterator it = pMap->begin(); it != pMap->end(); ++it)
        delete it->second;
    pMap->clear();
}

template <class K, class T>
static T* FindMapValue(std::map<K, T*>* pMap, K key)
{
    typename std::map<K, T*>::iterator it = pMap->find(key);
    if (it == pMap->end())
        return NULL;
    return it->second;
}

// 0x405680
CServerArchitecture::CServerArchitecture()
{
    g_pServerArchitecture = this;
    m_pCurrentDivision = NULL;
}

// ---------------------------------------------------------------------------------------------
// Lookups

// 0x407880
CERT_MODULE* CServerArchitecture::FindModuleByName(const char* pszName)
{
    std::string strName(pszName);
    _strlwr_s(&strName[0], strName.size() + 1);
    std::map<std::string, CERT_MODULE*>::iterator it = m_mapModuleByName.find(strName);
    if (it == m_mapModuleByName.end())
        return NULL;
    return it->second;
}

// 0x407820
CERT_MODULE* CServerArchitecture::FindModuleByID(BYTE byModuleID)
{
    return FindMapValue(&m_mapModule, byModuleID);
}

// 0x4079E0
CERT_MACHINE* CServerArchitecture::FindMachine(DWORD dwMachineID)
{
    return FindMapValue(&m_mapMachine, dwMachineID);
}

// 0x407A40
SERVER_BODY* CServerArchitecture::FindServerBody(WORD wBodyID)
{
    return FindMapValue(&m_mapServerBody, wBodyID);
}

// 0x407AA0
SM_SERVER_FACULTY* CServerArchitecture::GetServerFaculty(WORD wBodyID)
{
    return FindMapValue(&m_mapServerFaculty, wBodyID);
}

// 0x407B00
SERVER_CORD* CServerArchitecture::FindServerCord(DWORD dwCordID)
{
    return FindMapValue(&m_mapServerCord, dwCordID);
}

// 0x4080B0
SM_DIVISION_STATUS* CServerArchitecture::GetDivisionStatus(BYTE byDivisionID)
{
    return FindMapValue(&m_mapDivisionStatus, byDivisionID);
}

// 0x408110
SM_SHARD_STATUS* CServerArchitecture::GetShardStatus(WORD wShardID)
{
    return FindMapValue(&m_mapShardStatus, wShardID);
}

// 0x408610
SM_MACHINE_STATUS* CServerArchitecture::GetMachineStatus(DWORD dwMachineID)
{
    return FindMapValue(&m_mapMachineStatus, dwMachineID);
}

// 0x408670
CERT_SHARD* CServerArchitecture::FindShard(WORD wShardID)
{
    return FindMapValue(&m_mapShard, wShardID);
}

// 0x4086D0
CERT_CONTENT* CServerArchitecture::FindContent(BYTE byContentID)
{
    return FindMapValue(&m_mapContent, byContentID);
}

// 0x404E40..0x404EF0
CertModuleList* CServerArchitecture::GetModuleList()                 { return &m_listModule; }
CertContentList* CServerArchitecture::GetContentList()               { return &m_listContent; }
CertDivisionList* CServerArchitecture::GetDivisionList()             { return &m_listDivision; }
CertFarmList* CServerArchitecture::GetFarmList()                     { return &m_listFarm; }
CertFarmContentList* CServerArchitecture::GetFarmContentList()       { return &m_listFarmContent; }
CertShardList* CServerArchitecture::GetShardList()                   { return &m_listShard; }
CertMachineList* CServerArchitecture::GetMachineList()               { return &m_listMachine; }
ServerBodyList* CServerArchitecture::GetServerBodyList()             { return &m_listServerBody; }
ServerCordList* CServerArchitecture::GetServerCordList()             { return &m_listServerCord; }
CertDataSettingList* CServerArchitecture::GetSecurityDescList()      { return &m_listSecurityDesc; }
CertDataGroupList* CServerArchitecture::GetSecurityGroupList()       { return &m_listSecurityGroup; }

CertDataGroupIPList* CServerArchitecture::GetSecurityGroupAssignList()
{
    return &m_listSecurityGroupAssign;
}

// 0x404F00
CERT_DIVISION* CServerArchitecture::GetCurrentDivision()
{
    return m_pCurrentDivision;
}

// 0x404F10
CertContentList* CServerArchitecture::GetCurrentContentList()
{
    return &m_listCurrentContent;
}

// ---------------------------------------------------------------------------------------------
// Running states and cords

// 0x408170
void CServerArchitecture::UpdateRunningState()
{
    UpdateDivisionRunningState();
    UpdateShardRunningState();
}

// 0x408190: a division runs when each of its own bodies (no shard body, no MachineManager or
// Certification) is in the running state.
void CServerArchitecture::UpdateDivisionRunningState()
{
    for (std::map<BYTE, SM_DIVISION_STATUS*>::iterator it = m_mapDivisionStatus.begin();
         it != m_mapDivisionStatus.end(); ++it)
    {
        DWORD bAllRunning = 1;
        for (ServerBodyList::iterator itBody = m_listServerBody.begin();
             itBody != m_listServerBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule == FindModuleByName("MachineManager")
                || pBody->pModule == FindModuleByName("Certification"))
                continue;
            if (pBody->byDivisionID == it->first && !pBody->pShard
                && pBody->nState != SM_BODY_STATE_RUNNING)
            {
                bAllRunning = 0;
                break;
            }
        }
        it->second->bAllRunning = bAllRunning;
    }
}

// 0x408300
void CServerArchitecture::UpdateShardRunningState()
{
    for (std::map<WORD, SM_SHARD_STATUS*>::iterator it = m_mapShardStatus.begin();
         it != m_mapShardStatus.end(); ++it)
    {
        DWORD bAllRunning = 1;
        for (ServerBodyList::iterator itBody = m_listServerBody.begin();
             itBody != m_listServerBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pShard && pBody->pShard->wID == it->first
                && pBody->nState != SM_BODY_STATE_RUNNING)
            {
                bAllRunning = 0;
                break;
            }
        }
        it->second->bAllRunning = bAllRunning;
    }
}

// 0x4084E0
void CServerArchitecture::CountServerCords(const WORD* pwBodyID, DWORD* pnCords, DWORD* pnUp,
                                           DWORD* pnDown)
{
    ServerCordList listCord;
    CollectServerCords(*pwBodyID, &listCord);
    *pnCords = (DWORD)listCord.size();
    *pnUp = 0;
    *pnDown = 0;
    for (ServerCordList::iterator it = listCord.begin(); it != listCord.end(); ++it)
    {
        DWORD dwStatus = (*it)->dwStatus;
        if (!dwStatus || dwStatus == SM_CORD_STATUS_DOWN)
            ++*pnDown;
        else
            ++*pnUp;
    }
}

// 0x408410
void CServerArchitecture::CollectServerCords(WORD wBodyID, ServerCordList* pList)
{
    pList->clear();
    for (ServerCordList::iterator it = m_listServerCord.begin(); it != m_listServerCord.end(); ++it)
    {
        SERVER_CORD* pCord = *it;
        if (pCord->wToID == wBodyID || pCord->wFromID == wBodyID)
            pList->push_back(pCord);
    }
}

// ---------------------------------------------------------------------------------------------
// Security

// 0x408760
bool CServerArchitecture::IsSecurityGroupAllowed(BYTE byGroupID, DWORD dwDescID)
{
    stdext::hash_map<BYTE, SMSecurityDescSet*>::iterator it = m_hmapGroupDesc.find(byGroupID);
    if (it == m_hmapGroupDesc.end())
        return false;
    SMSecurityDescSet* pSet = it->second;
    return pSet->find(dwDescID) != pSet->end();
}

// 0x408800
DWORD CServerArchitecture::FindSecurityDescID(const char* pszName)
{
    for (CertDataSettingList::iterator it = m_listSecurityDesc.begin();
         it != m_listSecurityDesc.end(); ++it)
    {
        CERT_DATA_SETTING* pDesc = *it;
        if (!_stricmp(pDesc->szName, pszName))
            return pDesc->dwValue;
    }
    return 0;
}

// 0x408730
bool CServerArchitecture::HasPermission(const char* pszSecurityDesc)
{
    DWORD dwDescID = FindSecurityDescID(pszSecurityDesc);
    if (!dwDescID)
        return false;
    return IsSecurityGroupAllowed(g_SMCSetting.bySecurityGroup, dwDescID);
}

// 0x408880
CERT_DATA_GROUP* CServerArchitecture::FindSecurityGroup(BYTE byGroupID)
{
    stdext::hash_map<BYTE, CERT_DATA_GROUP*>::iterator it = m_hmapGroup.find(byGroupID);
    if (it == m_hmapGroup.end())
        return NULL;
    return it->second;
}

// 0x406750
bool CServerArchitecture::ReadSecurityData(CMassiveMsg* pMassive)
{
    BYTE byListStart;
    pMassive->Read(&byListStart, 1);
    ReadRecordList(pMassive, &m_listSecurityGroup);
    pMassive->Read(&byListStart, 1);
    ReadRecordList(pMassive, &m_listSecurityDesc);
    pMassive->Read(&byListStart, 1);
    ReadRecordList(pMassive, &m_listSecurityGroupAssign);

    for (CertDataGroupList::iterator it = m_listSecurityGroup.begin();
         it != m_listSecurityGroup.end(); ++it)
    {
        CERT_DATA_GROUP* pGroup = *it;
        SMSecurityDescSet* pSet = new SMSecurityDescSet;
        for (CertDataGroupIPList::iterator itAssign = m_listSecurityGroupAssign.begin();
             itAssign != m_listSecurityGroupAssign.end(); ++itAssign)
        {
            CERT_DATA_GROUP_IP* pAssign = *itAssign;
            if (pAssign->byGroupID == pGroup->byID)
                pSet->insert(pAssign->dwIP);
        }
        m_hmapGroupDesc.insert(std::make_pair(pGroup->byID, pSet));
        m_hmapGroup.insert(std::make_pair(pGroup->byID, pGroup));
    }
    return true;
}

// 0x407460
void CServerArchitecture::ClearSecurityData()
{
    m_hmapGroup.clear();
    DeleteRecordList(&m_listSecurityDesc);
    DeleteRecordList(&m_listSecurityGroup);
    DeleteRecordList(&m_listSecurityGroupAssign);
    for (stdext::hash_map<BYTE, SMSecurityDescSet*>::iterator it = m_hmapGroupDesc.begin();
         it != m_hmapGroupDesc.end(); ++it)
    {
        delete it->second;
    }
    m_hmapGroupDesc.clear();
}

// ---------------------------------------------------------------------------------------------
// Architecture

// 0x405910
bool CServerArchitecture::Build(CMassiveMsg* pMassive)
{
    ReadRecordList(pMassive, &m_listModule);
    ReadRecordList(pMassive, &m_listContent);
    ReadRecordList(pMassive, &m_listDivision);
    ReadRecordList(pMassive, &m_listFarm);
    ReadRecordList(pMassive, &m_listFarmContent);
    ReadRecordList(pMassive, &m_listShard);
    ReadRecordList(pMassive, &m_listMachine);
    ReadRecordList(pMassive, &m_listServerBody);
    ReadRecordList(pMassive, &m_listServerCord);

    for (CertModuleList::iterator it = m_listModule.begin(); it != m_listModule.end(); ++it)
    {
        CERT_MODULE* pModule = *it;
        m_mapModule.insert(std::make_pair(pModule->byID, pModule));
        std::string strName(pModule->szName);
        _strlwr_s(&strName[0], strName.size() + 1);
        m_mapModuleByName.insert(std::make_pair(strName, pModule));
    }

    for (CertFarmContentList::iterator it = m_listFarmContent.begin();
         it != m_listFarmContent.end(); ++it)
    {
        CERT_FARM_CONTENT* pFarmContent = *it;
        for (CertFarmList::iterator itFarm = m_listFarm.begin(); itFarm != m_listFarm.end();
             ++itFarm)
        {
            if ((*itFarm)->byID == pFarmContent->byFarmID)
            {
                pFarmContent->pFarm = *itFarm;
                break;
            }
        }
    }

    for (CertShardList::iterator it = m_listShard.begin(); it != m_listShard.end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        for (CertFarmList::iterator itFarm = m_listFarm.begin(); itFarm != m_listFarm.end();
             ++itFarm)
        {
            if ((*itFarm)->byID == pShard->byFarmID)
            {
                pShard->pFarm = *itFarm;
                break;
            }
        }
        m_mapShard.insert(std::make_pair(pShard->wID, pShard));
    }

    for (CertContentList::iterator it = m_listContent.begin(); it != m_listContent.end(); ++it)
        m_mapContent.insert(std::make_pair((*it)->byID, *it));

    for (CertMachineList::iterator it = m_listMachine.begin(); it != m_listMachine.end(); ++it)
    {
        CERT_MACHINE* pMachine = *it;
        m_mapMachine.insert(std::make_pair(pMachine->dwID, pMachine));
        SM_MACHINE_STATUS* pStatus = new SM_MACHINE_STATUS;
        memset(pStatus, 0, sizeof(*pStatus));
        m_mapMachineStatus.insert(std::make_pair(pMachine->dwID, pStatus));
    }

    for (ServerBodyList::iterator it = m_listServerBody.begin(); it != m_listServerBody.end();
         ++it)
    {
        SERVER_BODY* pBody = *it;
        pBody->pModule = FindModuleByID(pBody->byModuleID);
        pBody->pMachine = FindMachine(pBody->dwMachineID);
        pBody->pDivision = NULL;
        for (CertDivisionList::iterator itDiv = m_listDivision.begin();
             itDiv != m_listDivision.end(); ++itDiv)
        {
            if ((*itDiv)->byID == pBody->byDivisionID)
            {
                pBody->pDivision = *itDiv;
                break;
            }
        }
        pBody->pFarm = NULL;
        for (CertFarmList::iterator itFarm = m_listFarm.begin(); itFarm != m_listFarm.end();
             ++itFarm)
        {
            if ((*itFarm)->byID == pBody->byFarmID)
            {
                pBody->pFarm = *itFarm;
                break;
            }
        }
        pBody->pShard = NULL;
        for (CertShardList::iterator itShard = m_listShard.begin(); itShard != m_listShard.end();
             ++itShard)
        {
            if ((*itShard)->wID == pBody->wShardID)
            {
                pBody->pShard = *itShard;
                break;
            }
        }
        // The division's GlobalManager is its body without farm and shard.
        if (pBody->byDivisionID && !pBody->byFarmID && !pBody->wShardID
            && pBody->pModule == FindModuleByName("GlobalManager"))
        {
            pBody->pDivision->wGlobalManagerID = pBody->wID;
        }
        // Only a machine whose record already names a MachineManager gets it (the division
        // manager sends the field filled in).
        if (pBody->pMachine->wMachineManagerID
            && pBody->pModule == FindModuleByName("MachineManager"))
        {
            pBody->pMachine->wMachineManagerID = pBody->wID;
        }
        SM_SERVER_FACULTY* pFaculty = new SM_SERVER_FACULTY;
        pFaculty->dwResponseTime = 0;
        pFaculty->wPending = 0;
        m_mapServerFaculty.insert(std::make_pair(pBody->wID, pFaculty));
        m_mapServerBody.insert(std::make_pair(pBody->wID, pBody));
    }

    for (ServerCordList::iterator it = m_listServerCord.begin(); it != m_listServerCord.end(); ++it)
    {
        SERVER_CORD* pCord = *it;
        pCord->dwSessionID = 0;
        FindServerBody(pCord->wFromID);
        FindServerBody(pCord->wToID);
        m_mapServerCord.insert(std::make_pair(pCord->dwID, pCord));
    }

    for (CertDivisionList::iterator it = m_listDivision.begin(); it != m_listDivision.end(); ++it)
    {
        SM_DIVISION_STATUS* pStatus = new SM_DIVISION_STATUS;
        memset(pStatus, 0, sizeof(*pStatus));
        m_mapDivisionStatus.insert(std::make_pair((*it)->byID, pStatus));
    }

    for (CertShardList::iterator it = m_listShard.begin(); it != m_listShard.end(); ++it)
    {
        SM_SHARD_STATUS* pStatus = new SM_SHARD_STATUS;
        memset(pStatus, 0, sizeof(*pStatus));
        m_mapShardStatus.insert(std::make_pair((*it)->wID, pStatus));
    }

    UpdateRunningState();

    for (CertDivisionList::iterator it = m_listDivision.begin(); it != m_listDivision.end(); ++it)
    {
        if ((*it)->byID == m_byCurrentDivisionID)
        {
            m_pCurrentDivision = *it;
            break;
        }
    }
    BS_ASSERT_DIALOG(m_pCurrentDivision);

    CERT_FARM* pCurrentFarm = NULL;
    for (CertFarmList::iterator it = m_listFarm.begin(); it != m_listFarm.end(); ++it)
    {
        if ((*it)->byDivisionID == m_byCurrentDivisionID)
        {
            pCurrentFarm = *it;
            break;
        }
    }
    BS_ASSERT_DIALOG(pCurrentFarm);

    for (CertFarmContentList::iterator it = m_listFarmContent.begin();
         it != m_listFarmContent.end(); ++it)
    {
        if ((*it)->byFarmID == pCurrentFarm->byID)
            m_listCurrentContent.push_back(FindContent((*it)->byContentID));
    }

    SMLog(SM_LOG_NOTIFY, "successfully retrieve server architecture information");
    return true;
}

// 0x406A60
void CServerArchitecture::Clear()
{
    m_mapModule.clear();
    m_mapModuleByName.clear();
    m_mapMachine.clear();
    m_mapServerBody.clear();
    m_mapServerCord.clear();
    m_mapContent.clear();
    m_mapShard.clear();
    DeleteMapValues(&m_mapServerFaculty);
    DeleteMapValues(&m_mapDivisionStatus);
    DeleteMapValues(&m_mapShardStatus);
    DeleteMapValues(&m_mapMachineStatus);
    DeleteRecordList(&m_listModule);
    DeleteRecordList(&m_listContent);
    DeleteRecordList(&m_listDivision);
    DeleteRecordList(&m_listFarm);
    DeleteRecordList(&m_listFarmContent);
    DeleteRecordList(&m_listShard);
    DeleteRecordList(&m_listMachine);
    DeleteRecordList(&m_listServerBody);
    DeleteRecordList(&m_listServerCord);
    ClearSecurityData();
    m_listCurrentContent.clear();
    m_pCurrentDivision = NULL;
    m_mapShardServiceType.clear();
}

// 0x4088F0
void CServerArchitecture::SetCurrentDivision(BYTE byDivisionID)
{
    m_byCurrentDivisionID = byDivisionID;
    m_pCurrentDivision = NULL;
    m_listCurrentContent.clear();
}

// ---------------------------------------------------------------------------------------------
// States from the division manager

// 0x407B60
void CServerArchitecture::OnServerStatus(CMassiveMsg* pMassive)
{
    BYTE byFlags;
    pMassive->Read(&byFlags, 1);
    if (byFlags & 1)
    {
        BYTE byMarker;
        pMassive->Read(&byMarker, 1);
        pMassive->Read(&byMarker, 1);
        while (byMarker != 2)
        {
            WORD wBodyID;
            int nState;
            pMassive->Read(&wBodyID, 2);
            pMassive->Read(&nState, 4);
            pMassive->Read(&byMarker, 1);
            SERVER_BODY* pBody = FindServerBody(wBodyID);
            if (pBody)
                pBody->nState = nState;
        }
        UpdateRunningState();
    }
    if (byFlags & 2)
    {
        BYTE byMarker;
        pMassive->Read(&byMarker, 1);
        pMassive->Read(&byMarker, 1);
        while (byMarker != 2)
        {
            DWORD dwCordID;
            DWORD dwStatus;
            pMassive->Read(&dwCordID, 4);
            pMassive->Read(&dwStatus, 4);
            pMassive->Read(&byMarker, 1);
            SERVER_CORD* pCord = FindServerCord(dwCordID);
            if (pCord)
                pCord->dwStatus = dwStatus;
        }
    }
}

// 0x407C90
void CServerArchitecture::OnUserCount(CMsg* pMsg)
{
    BYTE byDivisionID;
    DWORD dwUserCount;
    DWORD dwDailyVisitors;
    DWORD dwTotalVisitors;
    *pMsg >> byDivisionID;
    *pMsg >> dwUserCount;
    *pMsg >> dwDailyVisitors;
    *pMsg >> dwTotalVisitors;
    SM_DIVISION_STATUS* pStatus = GetDivisionStatus(byDivisionID);
    if (!pStatus)
    {
        pMsg->SkipRemaining();
        return;
    }
    pStatus->dwUserCount = dwUserCount;
    if (dwUserCount > s_dwPeakUserCount)
        s_dwPeakUserCount = dwUserCount;
    pStatus->dwDailyVisitors = dwDailyVisitors;
    pStatus->dwTotalVisitors = dwTotalVisitors;

    BYTE byShardCount;
    *pMsg >> byShardCount;
    for (int i = byShardCount; i > 0; --i)
    {
        WORD wShardID;
        WORD wUserCount;
        *pMsg >> wShardID;
        *pMsg >> wUserCount;
        // An unknown shard ID is skipped (the binary dereferences NULL).
        SM_SHARD_STATUS* pStatus = GetShardStatus(wShardID);
        if (pStatus)
            pStatus->dwUserCount = wUserCount;
    }

    if (!HasPermission("Detail_Statistics"))
        return;
    if (GetTickCount() - s_dwLastConcurrentUserLogTick <= 60000)
        return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    char szFileName[MAX_PATH];
    sprintf_s(szFileName, sizeof(szFileName), "ConcurrentUser_[%d-%d-%d].txt", st.wYear, st.wMonth,
              st.wDay);
    FILE* pFile;
    if (fopen_s(&pFile, szFileName, "a"))
        return;
    fprintf(pFile, "%d-%d-%d\t%02d:%02d:%02d\t%d\t%d\t%d\t%d\n", st.wYear, st.wMonth, st.wDay,
            st.wHour, st.wMinute, st.wSecond, pStatus->dwUserCount, s_dwPeakUserCount,
            pStatus->dwDailyVisitors, pStatus->dwTotalVisitors);
    fclose(pFile);
    s_dwLastConcurrentUserLogTick = GetTickCount();
}

// ---------------------------------------------------------------------------------------------
// Shard service types

// 0x408940
BYTE CServerArchitecture::GetShardServiceType(WORD wShardID)
{
    std::map<WORD, BYTE>::iterator it = m_mapShardServiceType.find(wShardID);
    if (it == m_mapShardServiceType.end())
        return SM_SHARD_SERVICE_EXAMINE;
    return it->second;
}

// 0x4089A0
void CServerArchitecture::SetShardServiceType(WORD wShardID, BYTE byType)
{
    m_mapShardServiceType[wShardID] = byType;
}
