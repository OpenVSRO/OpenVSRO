#include "project/machine_instance.h"
#include <tlhelp32.h>
#include "MachineManagerMainProcess.h"

#include <stdlib.h>
#include <string.h>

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

// Without a window the process is found by its exe name "<pszName>.exe".
bool CMachineManagerMainProcess::CloseOrTerminateProcess(const char* pszName)
{
    DWORD dwProcessID = 0;
    HWND hWnd = FindWindowA(pszName, pszName);
    if (hWnd)
    {
        if (!GetWindowThreadProcessId(hWnd, &dwProcessID))
            return false;
    }
    else
    {
        dwProcessID = FindOtherProcessByExeName(pszName);
        if (!dwProcessID)
            return false;
    }
    HANDLE hProcess = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, dwProcessID);
    if (!hProcess)
        return false;
    // MM-003: a NULL window posts to our own thread. Preserve the normal grace period.
    if (hWnd)
        PostMessageA(hWnd, WM_CLOSE, 0, 0);
    DWORD dwTimeout = 15000;
    if (CMachineManager::FindShutdownProcessTimeoutConfig())
        dwTimeout = atol(CMachineManager::FindShutdownProcessTimeoutConfig());
    DWORD dwWait = WaitForSingleObject(hProcess, dwTimeout);
    if (dwWait == WAIT_TIMEOUT && TerminateProcess(hProcess, (UINT)-1))
    {
        LogPrintf(0x1000000, "terminate server process abnormaly : %s", pszName);
        dwWait = WaitForSingleObject(hProcess, dwTimeout);
    }
    CloseHandle(hProcess);
    return dwWait == WAIT_OBJECT_0;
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


namespace
{
SERVER_BODY* ReadControlledBody(CMsg* message)
{
    BYTE moduleID = 0;
    WORD bodyID = 0;
    *message >> moduleID;
    if (message->GetUnreadSize() == sizeof(WORD)) *message >> bodyID;
    else if (message->GetUnreadSize()) return NULL;
    if (!g_pSelfBody) return NULL;
    if (bodyID)
    {
        SERVER_BODY* body = ServerBodyInfo_Find(bodyID);
        return body && body->byModuleID == moduleID && body->dwMachineID == g_pSelfBody->dwMachineID ? body : NULL;
    }
    SERVER_BODY* selected = NULL;
    for (ServerBodyList::iterator it = g_pServerBodyList->begin(); it != g_pServerBodyList->end(); ++it)
    {
        if ((*it)->byModuleID != moduleID || (*it)->dwMachineID != g_pSelfBody->dwMachineID) continue;
        if (selected) return NULL;
        selected = *it;
    }
    return selected;
}
DWORD FindInstanceProcess(const std::string& path)
{
    typedef BOOL (WINAPI* QueryImage)(HANDLE, DWORD, LPSTR, PDWORD);
    QueryImage query = reinterpret_cast<QueryImage>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "QueryFullProcessImageNameA"));
    if (!query) return 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32 entry = {}; entry.dwSize = sizeof(entry);
    DWORD found = 0;
    if (Process32First(snapshot, &entry)) do
    {
        if (entry.th32ProcessID == GetCurrentProcessId()) continue;
        HANDLE process = OpenProcess(0x1000, FALSE, entry.th32ProcessID);
        if (!process) continue;
        char image[MAX_PATH]; DWORD size = MAX_PATH;
        if (query(process, 0, image, &size) && _stricmp(image, path.c_str()) == 0) found = entry.th32ProcessID;
        CloseHandle(process);
        if (found) break;
    } while (Process32Next(snapshot, &entry));
    CloseHandle(snapshot);
    return found;
}
BOOL CALLBACK CloseInstanceWindow(HWND window, LPARAM parameter)
{
    DWORD pid = 0; GetWindowThreadProcessId(window, &pid);
    if (pid == static_cast<DWORD>(parameter)) PostMessageA(window, WM_CLOSE, 0, 0);
    return TRUE;
}
bool StopInstanceProcess(const std::string& path)
{
    DWORD pid = FindInstanceProcess(path);
    if (!pid) return false;
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, pid);
    if (!process) return false;
    EnumWindows(CloseInstanceWindow, static_cast<LPARAM>(pid));
    DWORD timeout = 15000;
    const char* configured = CMachineManager::FindShutdownProcessTimeoutConfig();
    if (configured) timeout = static_cast<DWORD>(atol(configured));
    bool stopped = WaitForSingleObject(process, timeout) == WAIT_OBJECT_0;
    if (!stopped) stopped = TerminateProcess(process, static_cast<UINT>(-1)) != FALSE;
    if (stopped) WaitForSingleObject(process, 5000);
    CloseHandle(process);
    return stopped;
}
}

// The optional body ID extends legacy module-only control without changing SMC packets.
void CMachineManagerMainProcess::OnMsg_6301(CMsg* pMsg, DWORD dwRelayID, DWORD, CMassiveMsg*)
{
    SERVER_BODY* body = ReadControlledBody(pMsg);
    std::string path;
    bool started = false;
    if (body && MachineInstancePath(body, &path) &&
        (!FindInstanceProcess(path) || StopInstanceProcess(path)))
    {
        const size_t slash = path.find_last_of("\\/");
        std::string directory = slash == std::string::npos ? g_ServerGlobals.szModuleDir : path.substr(0, slash);
        char command[2 * MAX_PATH];
        sprintf_s(command, sizeof(command), "\"%s\"", path.c_str());
        STARTUPINFOA startup = {}; startup.cb = sizeof(startup);
        PROCESS_INFORMATION process = {};
        started = CreateProcessA(path.c_str(), command, NULL, NULL, FALSE, 0, NULL, directory.c_str(), &startup, &process) != FALSE;
        if (started) { CloseHandle(process.hThread); CloseHandle(process.hProcess); }
        LogPrintf(started ? 0 : 0x2000000, "Machine instance start: body=%u port=%u path=%s result=%u",
                  body->wID, body->wPort, path.c_str(), started);
    }
    CMsg* reply = g_pBSNet->AllocMsg(FALSE); reply->SetOpcode(MACHINE_MSG_START_PROCESS_ACK);
    BYTE result = started ? 1 : 2; *reply << result;
    if (!started) { BYTE error = MACHINE_ERROR_PROCESS; *reply << error; }
    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, reply);
}

void CMachineManagerMainProcess::OnMsg_6302(CMsg* pMsg, DWORD dwRelayID, DWORD, CMassiveMsg*)
{
    SERVER_BODY* body = ReadControlledBody(pMsg);
    std::string path;
    bool stopped = body && MachineInstancePath(body, &path) && StopInstanceProcess(path);
    CMsg* reply = g_pBSNet->AllocMsg(FALSE); reply->SetOpcode(MACHINE_MSG_STOP_PROCESS_ACK);
    BYTE result = stopped ? 1 : 2; *reply << result;
    if (!stopped) { BYTE error = MACHINE_ERROR_PROCESS; *reply << error; }
    LogPrintf(stopped ? 0 : 0x1000000, "Machine instance stop: body=%u result=%u", body ? body->wID : 0, stopped);
    SendRelayReply(pMsg->m_dwSessionID, dwRelayID, reply);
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
