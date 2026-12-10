#include "MachineManagerMainProcess.h"

#include <stdlib.h>
#include <string.h>
#include <tlhelp32.h>

#include "MachineManager.h"
#include "PerfCounter.h"
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerApp.h"
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerDataExtern.h"

#include <strsafe.h>

using namespace ServerFramework;

BS_IMPLEMENT_DYNCREATE(CMachineManagerMainProcess, &CServerProcessMain::classCServerProcessMain)

bool CMachineManagerMainProcess::BuildModuleExePath(char* pszPath, const char* pszName)
{
    if (FAILED(StringCchCopyA(pszPath, MAX_PATH, g_ServerGlobals.szModuleDir))
        || FAILED(StringCchCatA(pszPath, MAX_PATH, "\\"))
        || FAILED(StringCchCatA(pszPath, MAX_PATH, pszName))
        || FAILED(StringCchCatA(pszPath, MAX_PATH, ".exe")))
    {
        BSAssertFail();
        return false;
    }
    return true;
}

// BUG(MM-003): without a window WM_CLOSE goes to the calling thread's own queue; such a module
// is always terminated after the timeout. The image path is checked before any process is
// signalled or terminated so a same-named unrelated process is never selected.
static bool IsExpectedModuleImage(DWORD dwProcessID, const char* pszExpectedPath)
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, dwProcessID);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return false;
    MODULEENTRY32A module;
    memset(&module, 0, sizeof(module));
    module.dwSize = sizeof(module);
    bool matches = false;
    if (Module32FirstA(hSnapshot, &module))
    {
        char fullPath[MAX_PATH];
        const DWORD length = GetFullPathNameA(module.szExePath, MAX_PATH, fullPath, NULL);
        matches = length && length < MAX_PATH && lstrcmpiA(fullPath, pszExpectedPath) == 0;
    }
    CloseHandle(hSnapshot);
    return matches;
}

static DWORD FindModuleProcessByPath(const char* pszExpectedPath)
{
    const char* pszBaseName = strrchr(pszExpectedPath, '\\');
    pszBaseName = pszBaseName ? pszBaseName + 1 : pszExpectedPath;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return 0;
    PROCESSENTRY32A process;
    memset(&process, 0, sizeof(process));
    process.dwSize = sizeof(process);
    DWORD dwProcessID = 0;
    if (Process32FirstA(hSnapshot, &process))
    {
        do
        {
            if (process.th32ProcessID != GetCurrentProcessId() &&
                lstrcmpiA(process.szExeFile, pszBaseName) == 0 &&
                IsExpectedModuleImage(process.th32ProcessID, pszExpectedPath))
            {
                if (dwProcessID)
                {
                    dwProcessID = 0;
                    break;
                }
                dwProcessID = process.th32ProcessID;
            }
        } while (Process32NextA(hSnapshot, &process));
    }
    CloseHandle(hSnapshot);
    return dwProcessID;
}

bool CMachineManagerMainProcess::CloseOrTerminateProcess(const char* pszName)
{
    char szPath[MAX_PATH];
    char szExpectedPath[MAX_PATH];
    if (!BuildModuleExePath(szPath, pszName))
        return false;
    const DWORD pathLength = GetFullPathNameA(szPath, MAX_PATH, szExpectedPath, NULL);
    if (!pathLength || pathLength >= MAX_PATH)
        return false;
    const DWORD dwProcessID = FindModuleProcessByPath(szExpectedPath);
    if (!dwProcessID)
    {
        LogPrintf(0x2000000,
                  "refuse to stop module process: no unique process matches configured path %s",
                  szExpectedPath);
        return false;
    }

    HANDLE hProcess = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE,
                                  FALSE, dwProcessID);
    if (!hProcess)
    {
        LogPrintf(0x2000000, "cannot open expected module process %s", pszName);
        return false;
    }
    if (!IsExpectedModuleImage(dwProcessID, szExpectedPath))
    {
        LogPrintf(0x2000000, "refuse to signal changed module process image : %s", pszName);
        CloseHandle(hProcess);
        return false;
    }
    HWND hWnd = FindWindowA(pszName, pszName);
    if (hWnd)
    {
        DWORD windowProcessID = 0;
        GetWindowThreadProcessId(hWnd, &windowProcessID);
        if (windowProcessID != dwProcessID)
            hWnd = NULL;
    }
    if (hWnd)
        PostMessageA(hWnd, WM_CLOSE, 0, 0);
    DWORD dwTimeout = 15000;
    if (CMachineManager::FindShutdownProcessTimeoutConfig())
        dwTimeout = atol(CMachineManager::FindShutdownProcessTimeoutConfig());
    DWORD waitResult = WaitForSingleObject(hProcess, dwTimeout);
    if (waitResult == WAIT_TIMEOUT)
    {
        if (!TerminateProcess(hProcess, (UINT)-1) ||
            WaitForSingleObject(hProcess, 5000) != WAIT_OBJECT_0)
        {
            LogPrintf(0x2000000, "failed to stop expected module process : %s", pszName);
            CloseHandle(hProcess);
            return false;
        }
        LogPrintf(0x1000000, "terminate server process abnormaly : %s", pszName);
    }
    else if (waitResult != WAIT_OBJECT_0)
    {
        LogPrintf(0x2000000, "cannot wait for expected module process : %s", pszName);
        CloseHandle(hProcess);
        return false;
    }
    CloseHandle(hProcess);
    return true;
}

// ---------------------------------------------------------------------------------------------
// CMachineManagerMainProcess

CMachineManagerMainProcess::CMachineManagerMainProcess()
{
}

CMachineManagerMainProcess::~CMachineManagerMainProcess()
{
}

BOOL CMachineManagerMainProcess::Initialize(void* pOwner, void* pParam)
{
    return CServerProcessMain::Initialize(pOwner, pParam) != FALSE;
}

void CMachineManagerMainProcess::InitMsgHandlers()
{
    CServerProcessMain::InitMsgHandlers();
    RegisterHandler(MACHINE_MSG_START_PROCESS_REQ, &CMachineManagerMainProcess::OnMsg_6301);
    RegisterHandler(MACHINE_MSG_STOP_PROCESS_REQ, &CMachineManagerMainProcess::OnMsg_6302);
    RegisterHandler(MACHINE_MSG_PERF_STATS_REQ, &CMachineManagerMainProcess::OnMsg_6304);
}

static void WriteResult(CMsg* pReply, BYTE byResult, BYTE byError)
{
    pReply->WriteBytes(&byResult, 1);
    pReply->WriteBytes(&byError, 1);
}

// {BYTE module ID}: (re)starts <module dir>\<module name>.exe with the module directory as
// current directory. A running instance is stopped first.
void CMachineManagerMainProcess::OnMsg_6301(CMsg* pMsg, DWORD dwRelayID, DWORD, CMassiveMsg*)
{
    BYTE byModuleID;
    *pMsg >> byModuleID;
    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(MACHINE_MSG_START_PROCESS_ACK);
    if (!g_pSelfBody)
    {
        WriteResult(pReply, 2, MACHINE_ERROR_NOT_CERTIFIED);
    }
    else
    {
        CERT_MODULE* pModule = CertModule_FindById(byModuleID);
        if (!pModule)
        {
            WriteResult(pReply, 2, MACHINE_ERROR_UNKNOWN_MODULE);
        }
        else
        {
            const char* pszName = pModule->szName;
            if (SingleInstance_Exists(pszName))
            {
                if (!CMachineManagerMainProcess::CloseOrTerminateProcess(pszName))
                {
                    WriteResult(pReply, 2, MACHINE_ERROR_PROCESS);
                    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, pReply);
                    return;
                }
            }
            char szPath[MAX_PATH];
            if (!CMachineManagerMainProcess::BuildModuleExePath(szPath, pszName))
            {
                LogPrintf(0x2000000, "cannot build process path for module : %s", pszName);
                WriteResult(pReply, 2, MACHINE_ERROR_PROCESS);
                SendRelayReply(pMsg->m_dwSessionID, dwRelayID, pReply);
                return;
            }
            STARTUPINFOA si;
            memset(&si, 0, sizeof(si));
            PROCESS_INFORMATION pi;
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            if (CreateProcessA(szPath, szPath, NULL, NULL, FALSE, 0, NULL,
                               g_ServerGlobals.szModuleDir, &si, &pi))
            {
                // The new process runs on its own: its handles are not needed.
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                BYTE byResult = 1;
                pReply->WriteBytes(&byResult, 1);
            }
            else
            {
                LogPrintf(0x2000000, "invalid path : %s", szPath);
                WriteResult(pReply, 2, MACHINE_ERROR_PROCESS);
            }
        }
    }
    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, pReply);
}

// {BYTE module ID}: stops the running module.
void CMachineManagerMainProcess::OnMsg_6302(CMsg* pMsg, DWORD dwRelayID, DWORD, CMassiveMsg*)
{
    BYTE byModuleID;
    *pMsg >> byModuleID;
    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(MACHINE_MSG_STOP_PROCESS_ACK);
    if (!g_pSelfBody)
    {
        WriteResult(pReply, 2, MACHINE_ERROR_NOT_CERTIFIED);
    }
    else
    {
        CERT_MODULE* pModule = CertModule_FindById(byModuleID);
        if (!pModule)
        {
            WriteResult(pReply, 2, MACHINE_ERROR_UNKNOWN_MODULE);
        }
        else if (!SingleInstance_Exists(pModule->szName))
        {
            WriteResult(pReply, 2, MACHINE_ERROR_PROCESS);
        }
        else
        {
            if (CMachineManagerMainProcess::CloseOrTerminateProcess(pModule->szName))
            {
                BYTE byResult = 1;
                pReply->WriteBytes(&byResult, 1);
            }
            else
                WriteResult(pReply, 2, MACHINE_ERROR_PROCESS);
        }
    }
    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, pReply);
}

// Collects the counters and answers {1, processor (value, min, max, mean), memory (...)};
// a counter PDH did not accept is sent as zeros.
void CMachineManagerMainProcess::OnMsg_6304(CMsg* pMsg, DWORD dwRelayID, DWORD, CMassiveMsg*)
{
    PerfCounter_CollectAll();
    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(MACHINE_MSG_PERF_STATS_ACK);
    BYTE byResult = 1;
    pReply->WriteBytes(&byResult, 1);
    for (int nIndex = PERF_COUNTER_PROCESSOR; nIndex <= PERF_COUNTER_MEMORY; ++nIndex)
    {
        LONG lValue = 0;
        LONG lMin = 0;
        LONG lMax = 0;
        LONG lMean = 0;
        PerfCounter_GetValues(nIndex, &lValue, &lMin, &lMax, &lMean);
        pReply->WriteBytes(&lValue, 4);
        pReply->WriteBytes(&lMin, 4);
        pReply->WriteBytes(&lMax, 4);
        pReply->WriteBytes(&lMean, 4);
    }
    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, pReply);
}
