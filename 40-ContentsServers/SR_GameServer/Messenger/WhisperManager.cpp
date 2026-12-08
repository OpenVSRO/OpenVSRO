#include "WhisperManager.h"

#include "SR_GameServer/Item/InstanceItem.h"          // CMsgStream g_PCDataStream

#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/Char/PCClientConfig.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_WhisperBlockingJob.h"

namespace WMGR
{

// The posting of sub_4356F0 / sub_435AE0: 0 when the job went to the second overlap task, 4
// (the job released) when it could not be made or posted.
static int WhisperManager_PostJob(int nOp, const std::string& strName, CGObjPC* pOwner)
{
    AQ_WhisperBlockingJob* pJob = AQ_WhisperBlockingJob::Alloc();
    if (pJob->Init(nOp, strName.c_str(), pOwner))
    {
        CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[1];
        if (GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask))
            return 0;
    }
    pJob->ReturnToPool();
    return 4;
}

// sub_4356A0
void CWhisperManager::Release()
{
    if (g_pShardDB)
        m_setName.clear();
    else if (m_setName.size())
        BSAssertFail();
}

// sub_435DB0
int CWhisperManager::Find(std::string strName)
{
    if (m_setName.find(strName) != m_setName.end())
        return 2;
    return 3;
}

// sub_4356F0
int CWhisperManager::AddBlock(std::string strName)
{
    if (Find(strName) == 2)
        return 2;
    if (m_setName.size() >= 20)
        return 1;
    if (!m_pOwner)
        return 4;
    const char* pszName = strName.c_str();
    const char* pszOwner = GObj_Cast(m_pOwner)->GetCharName();
    int nOwnerLength = lstrlenA(pszOwner);
    if (CompareStringA(0x400, 0, pszName, lstrlenA(pszName), pszOwner, nOwnerLength) == 2)
        return 3;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strResult))
        return 4;
    return WhisperManager_PostJob(1, strName, m_pOwner);
}

// sub_435AE0
int CWhisperManager::DelBlock(std::string strName)
{
    if (!m_setName.size())
        return 3;
    if (Find(strName) == 3)
        return 3;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strResult))
        return 4;
    return WhisperManager_PostJob(2, strName, m_pOwner);
}

// sub_435930
int CWhisperManager::OnAddBlockDone(ServerFramework::COverlapJob_Local* pJob)
{
    switch (WhisperJob_GetResult(pJob))
    {
    case 1:
        return 3;
    case 2:
        return 1;
    case 3:
        return 2;
    case 100:
        m_setName.insert(std::string(WhisperJob_GetName(pJob)));
        return 0;
    default:
        return 4;
    }
}

// sub_435CD0
int CWhisperManager::OnDelBlockDone(ServerFramework::COverlapJob_Local* pJob)
{
    if (!pJob)
    {
        BSAssertFail();
        return 4;
    }
    switch (WhisperJob_GetResult(pJob))
    {
    case 1:
        return 2;
    case 100:
        m_setName.erase(std::string(WhisperJob_GetName(pJob)));
        return 0;
    default:
        return 4;
    }
}

// sub_435AA0
void CWhisperManager::AddLoadedName(const std::string& strName)
{
    if (m_setName.find(strName) == m_setName.end())
        m_setName.insert(strName);
}

// sub_435EB0: the count includes empty names, which are not written.
void CWhisperManager::Write()
{
    g_PCDataStream.Write<BYTE>((BYTE)m_setName.size());
    for (NameSet::iterator it = m_setName.begin(); it != m_setName.end(); ++it)
    {
        std::string strName(*it);
        if (strName.size())
            g_PCDataStream.WriteString(strName.c_str());
    }
}

} // namespace WMGR
