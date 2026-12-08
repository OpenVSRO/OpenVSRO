#include "ShardManager.h"

#include <signal.h>
#include <stdlib.h>

#include "BSNet/IBSNet.h"
#include "ServerFramework/LogQueue.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/ServerProcess.h"
#include "MainProcess.h"
#include "OverlappedJobMgr.h"
#include "SR_ShardManager/Guild/Guild.h"
#include "SR_ShardManager/Community/TrainingCamp.h"
#include "SR_ShardManager/GameWorld/GameWorld.h"
#include "GMLevelManager.h"
#include "SR_ShardManager/Guild/CrestUploader.h"
#include "SR_ShardManager/AdminQuery/ShardMaintainer.h"
#include "SR_ShardManager/Community/AssociationReputation.h"
#include "SR_ShardManager/AdminQuery/OneByOneProcessor.h"
#include "MultifarmBillingChecker.h"
#include "MainProcessWorld1.h"

using namespace ServerFramework;

extern IBSNet* g_pBSNet;

CShardManager g_ShardManager;

volatile LONG g_bShardWatchdogRun = 1;
HANDLE g_hShardWatchdogThread;

// ---------------------------------------------------------------------------------------------
// Watchdog

DWORD WINAPI CShardManager::WatchdogThread(LPVOID)
{
    DWORD dwLastAssert = 0;
    while (g_bShardWatchdogRun)
    {
        if (!g_pMainProcess)
            BSAssertFail();
        volatile LONG lTick = 0;
        InterlockedExchange(&lTick, g_pMainProcess->m_dwLoopTick);
        DWORD dwTick = (DWORD)lTick;
        if (dwTick)
        {
            DWORD dwNow = GetTickCount();
            if (abs((int)(dwNow - dwTick)) > 10000 && dwNow - dwLastAssert > 10000)
            {
                BSAssertFail();
                dwLastAssert = GetTickCount();
            }
        }
        Sleep(10);
    }
    return 0;
}

BOOL CShardManager::StartWatchdogThread()
{
    DWORD dwThreadID = 0;
    g_hShardWatchdogThread = CreateThread(NULL, 0, CShardManager::WatchdogThread, NULL, 0,
                                          &dwThreadID);
    return SetThreadPriority(g_hShardWatchdogThread, THREAD_PRIORITY_BELOW_NORMAL);
}

int __cdecl CShardManager::LogOnExit()
{
    FatalLog_AppendLine("OnExit() Called");
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CShardManager

void CShardManager::SetDefaultEngineConfig()
{
    CServerApp::SetDefaultEngineConfig();
    m_EngineParam.bSecurityMode = 3;
}

// 0x40b600 (the SIGABRT handler of RegisterMainProcessTask): one line in the fatal log.
void __cdecl CShardManager::OnAbort(int)
{
    FatalLog_AppendLine("OnAbort() Called");
}

// Registers a task class and starts one worker.
static bool RegisterTask(DWORD dwTaskID, CRuntimeClass* pClass)
{
    return g_pBSNet->RegisterProactor(dwTaskID, NULL, pClass, NULL)
        && g_pBSNet->StartProactorWorkers(dwTaskID, 1, 0, 0, 0, NULL);
}

bool CShardManager::RegisterMainProcessTask()
{
    _onexit(CShardManager::LogOnExit);
    signal(SIGABRT, CShardManager::OnAbort);
    BSInstallSETranslator();
    if (!g_pBSNet)
        BSAssertFail();

    if (!RegisterTask(SHARD_TASK_MAIN, &CMainProcess::classCMainProcess))
        return false;
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = g_pBSNet->GetProactor(SHARD_TASK_MAIN);
    if (pMain->m_pMainTask)
        BSAssertFail();
    pMain->m_pMainTask = pTask;

    if (!RegisterTask(SHARD_TASK_OVERLAP, &CServerProcessOverlap::classCServerProcessOverlap))
        return false;
    pTask = g_pBSNet->GetProactor(SHARD_TASK_OVERLAP);
    pMain = GetSingleton_CMainProcess();
    if (!pTask)
        BSAssertFail();
    pMain->m_pOverlapProcessTask = pTask;

    if (!RegisterTask(SHARD_TASK_SHARD_MAINTAINER, &CShardMaintainer::classCShardMaintainer))
        return false;

    if (!RegisterTask(SHARD_TASK_CREST_UPLOADER, &CCrestUploader::classCCrestUploader))
        return false;
    pTask = g_pBSNet->GetProactor(SHARD_TASK_CREST_UPLOADER);
    pMain = GetSingleton_CMainProcess();
    if (!pTask)
        BSAssertFail();
    pMain->m_pCrestUploaderTask = pTask;

    if (!RegisterTask(SHARD_TASK_ONE_BY_ONE, &COneByOneProcessor::classCOneByOneProcessor))
        return false;
    return g_pBSNet->RegisterProactor(SHARD_TASK_MULTIFARM_BILLING, NULL,
                                      &CMultifarmBillingServerActivatedChecker::classCMultifarmBillingServerActivatedChecker, NULL) != FALSE;
}

bool CShardManager::OnLocalDataInitialized()
{
    CERT_SHARD* pShard = g_pSelfBody->pShard;
    CShardDB* pDB = GetSingleton_CShardDB();
    // Every failure ends the initialisation with false (0x40b8b8 / 0x40b928); the result of
    // InitGameWorld is not checked.
    if (!pDB->Connect((const char*)pShard + 0x24, (const char*)pShard + 0x124))
    {
        LogPrintf(0x2000000, "DB Connection Failed!");
        return false;
    }
    if (!GetSingleton_CShardDB()->RegisterRefTables())
        return false;
    if (!GetSingleton_CShardDB()->RegisterInstanceTables())
        return false;
    if (!g_pGameWorldMgr)
        BSAssertFail();
    if (!g_pGameWorldMgr->DBInitialize())
    {
        LogPrintf(0x2000001, "Initialize GameWorld Failed!!");
        return false;
    }
    GetSingleton_CGMLevelManager()->Init();
    GetSingleton_CShardDB();
    GetSingleton_CGuildManager()->Load();
    if (!g_pTrainingCampManager)
        BSAssertFail();
    g_pTrainingCampManager->Load();
    GetSingleton_CAssociationReputationMgr()->LoadAssociations();
    GetSingleton_CMainProcess()->InitGameWorld();
    if (!g_pShardMaintainer)
        BSAssertFail();
    g_pShardMaintainer->LoadDeletedChars();
    GetSingleton_CCrestUploader();
    CMainProcess_IsCrestFtpEnabled();
    GetSingleton_COverlappedJobMgr();
    StartWatchdogThread();
    SetServerState(4);
    return true;
}

bool CShardManager::OnShutdown()
{
    if (!g_pGuildManager)
        BSAssertFail();
    GetSingleton_CGuildManager()->Clear();
    if (!g_pTrainingCampManager)
        BSAssertFail();
    if (!g_pTrainingCampManager)
        BSAssertFail();
    g_pTrainingCampManager->Clear();
    GetSingleton_CShardDB()->Disconnect();
    g_bShardWatchdogRun = 0;
    if (g_hShardWatchdogThread)
    {
        CloseHandle(g_hShardWatchdogThread);
        g_hShardWatchdogThread = NULL;
    }
    return true;
}

void CShardManager::OnSuspectedUserCommand(DWORD dwReserved, DWORD dwCommand)
{
    if (!dwReserved)
        SuspectedUser_LoadFromFile(GetSingleton_CMainProcess(), dwCommand);
}
