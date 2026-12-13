#include "Task.h"

#include <algorithm>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// CTask

CTask::CTask()
{
    m_pQueue = NULL;
    m_pThreadManager = NULL;
    m_desc.pJob = NULL;
    m_desc.pOwner = NULL;
}

CTask::~CTask()
{
    if (m_pQueue)       // a task whose queue was never created
        m_pQueue->Stop();
    if (m_desc.pJob)
        m_desc.pJob->SignalStop();
    StopThreads();
    m_pThreadManager = NULL;
    if (m_desc.pJob)
    {
        delete m_desc.pJob;
        m_desc.pJob = NULL;
    }
    if (m_pQueue)
    {
        m_pQueue->Close();
        if (m_pQueue)
            delete m_pQueue;
        m_pQueue = NULL;
    }
    m_listThreadIDs.clear();
    m_desc.Clear();
}

BOOL CTask::StartThreads(int nCount, int nPriority, unsigned nStackSize, DWORD dwCreateFlag,
                         THREAD_AFFINITY* pAffinity)
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_listThreadIDs.size() != 0)
        return TRUE;

    if (nCount <= 0 || !m_pThreadManager)
        return FALSE;
    m_desc.nPriority = nPriority;
    m_desc.dwStackSize = nStackSize;
    DWORD* pdwThreadIDs = new DWORD[nCount];
    memset(pdwThreadIDs, 0, nCount * sizeof(DWORD));
    m_nThreads = nCount;

    BOOL bResult = m_pThreadManager->CreateThreads(pAffinity, nCount, pdwThreadIDs, &m_desc,
                                                   dwCreateFlag);
    // CreateThreads fills a contiguous prefix before reporting a failed spawn.
    for (int i = 0; i < nCount && pdwThreadIDs[i]; ++i)
        m_listThreadIDs.push_back(pdwThreadIDs[i]);
    delete[] pdwThreadIDs;
    if (!bResult && !m_listThreadIDs.empty())
    {
        // An already running worker can be blocked in Pop(INFINITE).
        lock.Unlock();
        if (m_pQueue)
            m_pQueue->Stop();
        StopThreads();
    }
    return bResult;
}

BOOL CTask::StopThreads()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_pThreadManager && m_listThreadIDs.size() > 0)
    {
        // A worker may still need GetJob() while finishing its last message.
        lock.Unlock();
        BOOL bResult = m_pThreadManager->StopThreads(this);
        lock.Lock();
        m_listThreadIDs.clear();
        return bResult;
    }
    return FALSE;
}

// MachineManager 0x47ebf0
CThreadManager* CTask::GetThreadManager() const
{
    return m_pThreadManager;
}

// MachineManager 0x47ec40
int CTask::GetPriority() const
{
    return m_desc.nPriority;
}

// ---------------------------------------------------------------------------------------------
// CTaskManager

CTaskManager::CTaskManager()
{
}

CTaskManager::~CTaskManager()
{
    DeleteAllTasks();
}

void CTaskManager::DeleteAllTasks()
{
    for (TaskMap::iterator it = m_mapTasks.begin(); it != m_mapTasks.end(); )
    {
        CTask* pTask = it->second;
        m_mapTasks.erase(it++);
        if (pTask)
            delete pTask;
    }
    m_mapTasks.clear();
}

void CTaskManager::StopAllQueues()
{
    for (TaskMap::iterator it = m_mapTasks.begin(); it != m_mapTasks.end(); ++it)
    {
        if (it->second && it->second->m_pQueue)
            it->second->m_pQueue->Stop();
    }
}

// ---------------------------------------------------------------------------------------------
// CTask: suspend / resume (CNetEngine::ProactorSuspend / ProactorResume)

BOOL CTask::SuspendThreads()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_pThreadManager && m_listThreadIDs.size() > 0)
        return m_pThreadManager->SuspendThreads(this);
    return FALSE;
}

BOOL CTask::ResumeThreads()
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_pThreadManager && m_listThreadIDs.size() > 0)
        return m_pThreadManager->ResumeThreads(this);
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// CTaskManager: proactor map

CTask* CTaskManager::FindTask(DWORD dwID)
{
    CSingleLockBS lock(&m_cs, TRUE);
    TaskMap::iterator it = m_mapTasks.find(dwID);
    if (it == m_mapTasks.end())
        return NULL;
    return it->second;
}

BOOL CTaskManager::AddTask(DWORD dwID, CTask* pTask)
{
    CSingleLockBS lock(&m_cs, TRUE);
    if (m_mapTasks.find(dwID) != m_mapTasks.end())
        return FALSE;
    m_mapTasks[dwID] = pTask;
    return TRUE;
}

BOOL CTaskManager::RemoveAndDeleteTask(DWORD dwID)
{
    CSingleLockBS lock(&m_cs, TRUE);
    TaskMap::iterator it = m_mapTasks.find(dwID);
    if (it == m_mapTasks.end())
        return FALSE;
    CTask* pTask = it->second;
    if (pTask)
    {
        // A worker cannot join itself. Leave the task registered for its owner to remove.
        CSingleLockBS taskLock(&pTask->m_cs, TRUE);
        const DWORD dwCurrent = GetCurrentThreadId();
        if (std::find(pTask->m_listThreadIDs.begin(), pTask->m_listThreadIDs.end(), dwCurrent)
            != pTask->m_listThreadIDs.end())
            return FALSE;
    }
    m_mapTasks.erase(it);
    // Workers may look up other tasks while exiting.
    lock.Unlock();
    delete pTask;
    return TRUE;
}
