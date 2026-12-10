#include "ServerControlWindow.h"

#include <stdio.h>
#include <string>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerControl.h"

using namespace ServerFramework;

enum
{
    // The ping timer (WM_TIMER of the window).
    SC_PING_TIMER_ID        = 0x101,
    SC_PING_TIMER_ELAPSE    = 5000,
    SC_CONTROL_TIMER_ID     = 0x102,
    SC_CONTROL_TIMER_ELAPSE = 1000,
    SC_PIPE_TIMER_ID        = 0x103,
    SC_PIPE_TIMER_ELAPSE    = 50,
    SC_START_ALL_BUTTON     = 0x5101,
    SC_STOP_ALL_BUTTON      = 0x5102,
    SC_CERT_START_BUTTON    = 0x5103,
    SC_CERT_STOP_BUTTON     = 0x5104,
    SC_CERT_RESTART_BUTTON  = 0x5105,
    SC_SELECTED_START_BUTTON = 0x5106,
    SC_SELECTED_STOP_BUTTON = 0x5107,
    SC_SELECTED_RESTART_BUTTON = 0x5108,
    SC_REFRESH_BUTTON       = 0x5109,
};

namespace
{
    HWND s_hStartAllButton = NULL;
    HWND s_hStopAllButton = NULL;
    HWND s_hCertStartButton = NULL;
    HWND s_hCertStopButton = NULL;
    HWND s_hCertRestartButton = NULL;
    HWND s_hSelectedStartButton = NULL;
    HWND s_hSelectedStopButton = NULL;
    HWND s_hSelectedRestartButton = NULL;
    HWND s_hRefreshButton = NULL;
    HWND s_hDashboardStatus = NULL;
    HWND s_hCertificationDetails = NULL;
    HWND s_hDashboardList = NULL;

    HANDLE s_hCertificationProcess = NULL;
    HANDLE s_hCertificationOutput = NULL;
    HANDLE s_hCertificationStopEvent = NULL;
    char s_szCertificationExecutable[MAX_PATH] = "";
    char s_szCertificationConfiguration[MAX_PATH] = "";
    char s_szCertificationEvent[96] = "";
    char s_szCertificationLog[2048] = "";
    DWORD s_dwCertificationLogLength = 0;
    DWORD s_dwStartAllDeadline = 0;
    DWORD s_dwStopAllDeadline = 0;
    DWORD s_dwRestartDeadline = 0;
    DWORD s_dwCertificationStopDeadline = 0;
    DWORD s_dwCertificationExitCode = 0;
    DWORD s_dwCertificationProcessID = 0;
    DWORD s_dwBodyRestartDeadline = 0;
    WORD s_wSelectedBodyID = 0;
    WORD s_wRestartBodyID = 0;
    bool s_bHasSelectedBody = false;
    bool s_bBodyRestartPending = false;
    bool s_bCertificationProcessExited = false;
    bool s_bCertificationExitCodeAvailable = false;
    bool s_bCertificationProcessStateUnknown = false;
    bool s_bCertificationPipeErrorLogged = false;
    bool s_bCertificationProcessQueryErrorLogged = false;
    bool s_bCertificationUptimeErrorLogged = false;
    bool s_bCertificationStopTimeoutLogged = false;
    bool s_bStopAllStarting = false;
    bool s_bStartAllPending = false;
    bool s_bStopCertificationAfterAll = false;
    bool s_bCertificationStopPending = false;
    bool s_bRestartCertification = false;

    const char* ReadSetting(const char* sectionName, const char* key,
                            const char* fallback)
    {
        if (!g_pSMSetting)
            return fallback;
        const SMCSettingSectionMap::const_iterator section =
            g_pSMSetting->mapSection.find(sectionName);
        if (section == g_pSMSetting->mapSection.end() || !section->second)
            return fallback;
        const SMCSettingValueMap::const_iterator value = section->second->find(key);
        return value == section->second->end() ? fallback : value->second.c_str();
    }

    bool IsActiveState(int state)
    {
        return state == SC_BODY_STATE_OPERATING || state == SC_BODY_STATE_STANDBY;
    }

    SERVER_BODY* GetSelectedBody()
    {
        if (!s_hDashboardList)
            return NULL;
        const LRESULT selection = SendMessageA(s_hDashboardList, LB_GETCURSEL, 0, 0);
        if (selection == LB_ERR)
            return NULL;
        return reinterpret_cast<SERVER_BODY*>(
            SendMessageA(s_hDashboardList, LB_GETITEMDATA, selection, 0));
    }

    bool IsCertificationBody(const SERVER_BODY* body)
    {
        return body && body->pModule ==
               g_pSMArch->FindModuleByName("Certification");
    }

    bool IsProtectedControlModule(const SERVER_BODY* body)
    {
        if (!body || !body->pModule)
            return true;
        return body->pModule == g_pSMArch->FindModuleByName("GlobalManager") ||
               body->pModule == g_pSMArch->FindModuleByName("MachineManager");
    }

    bool IsExistingFile(const std::string& path)
    {
        const DWORD attributes = GetFileAttributesA(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES &&
               (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    bool ResolvePath(const char* path, std::string& resolved)
    {
        if (!path || !*path || !g_pSMSetting)
            return false;
        std::string combined(path);
        const bool hasDrivePrefix = combined.size() > 1 && combined[1] == ':';
        if (hasDrivePrefix &&
            (combined.size() < 3 || (combined[2] != '\\' && combined[2] != '/')))
            return false;
        const bool absolute = (hasDrivePrefix && combined.size() > 2) ||
                              combined[0] == '\\' || combined[0] == '/';
        if (!absolute)
            combined = std::string(g_pSMSetting->szCurrentDir) + "\\" + combined;
        char fullPath[MAX_PATH];
        const DWORD length = GetFullPathNameA(combined.c_str(), MAX_PATH, fullPath, NULL);
        if (length == 0 || length >= MAX_PATH)
            return false;
        resolved.assign(fullPath);
        return true;
    }

    bool FindCertificationExecutable(std::string& executable)
    {
        const char* configured = ReadSetting("CertificationServer", "Executable", NULL);
        if (configured)
            return ResolvePath(configured, executable) && IsExistingFile(executable);

        const char* candidates[] =
        {
            "CertificationServer.exe",
            "..\\..\\..\\..\\tools\\CertificationServer\\target\\release\\CertificationServer.exe",
            "..\\..\\..\\..\\tools\\CertificationServer\\target\\debug\\CertificationServer.exe",
            "tools\\CertificationServer\\target\\release\\CertificationServer.exe",
            "tools\\CertificationServer\\target\\debug\\CertificationServer.exe",
        };
        for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i)
        {
            if (ResolvePath(candidates[i], executable) && IsExistingFile(executable))
                return true;
        }
        return false;
    }

    bool FindCertificationConfig(const std::string& executable, std::string& config)
    {
        const char* configured = ReadSetting("CertificationServer", "Configuration", NULL);
        if (configured)
            return ResolvePath(configured, config) && IsExistingFile(config);

        std::string executableDirectory(executable);
        const size_t split = executableDirectory.find_last_of("\\/");
        if (split != std::string::npos)
            executableDirectory.resize(split);
        const char* executableCandidates[] =
        {
            "Config\\Certification.xml",
            "Certification.xml",
            "..\\..\\Config\\Certification.xml",
            "..\\..\\Certification.xml",
        };
        for (size_t i = 0; i < sizeof(executableCandidates) / sizeof(executableCandidates[0]);
             ++i)
        {
            const std::string candidate =
                executableDirectory + "\\" + executableCandidates[i];
            if (IsExistingFile(candidate))
            {
                config = candidate;
                return true;
            }
        }
        const char* smcCandidates[] =
        {
            "Config\\Certification.xml",
            "Certification.xml",
        };
        for (size_t i = 0; i < sizeof(smcCandidates) / sizeof(smcCandidates[0]); ++i)
        {
            if (ResolvePath(smcCandidates[i], config) && IsExistingFile(config))
                return true;
        }
        return false;
    }

    bool IsCertificationReady()
    {
        if (s_bCertificationProcessExited)
            return false;
        CERT_MODULE* certification = g_pSMArch->FindModuleByName("Certification");
        if (!certification)
            return false;
        ServerBodyList* bodies = g_pSMArch->GetServerBodyList();
        for (ServerBodyList::iterator it = bodies->begin(); it != bodies->end(); ++it)
        {
            if ((*it)->pModule == certification && IsActiveState((*it)->nState))
                return true;
        }
        return false;
    }

    bool AreDependentModulesOffline()
    {
        CERT_MODULE* certification = g_pSMArch->FindModuleByName("Certification");
        CERT_MODULE* globalManager = g_pSMArch->FindModuleByName("GlobalManager");
        CERT_MODULE* farmManager = g_pSMArch->FindModuleByName("FarmManager");
        CERT_MODULE* machineManager = g_pSMArch->FindModuleByName("MachineManager");
        ServerBodyList* bodies = g_pSMArch->GetServerBodyList();
        for (ServerBodyList::iterator it = bodies->begin(); it != bodies->end(); ++it)
        {
            SERVER_BODY* body = *it;
            if (body->pModule == certification || body->pModule == globalManager ||
                body->pModule == farmManager || body->pModule == machineManager)
                continue;
            if (body->nState != SC_BODY_STATE_OFFLINE &&
                body->nState != SC_BODY_STATE_CLOSED)
                return false;
        }
        return true;
    }

    bool AreMachineManagersReady()
    {
        CERT_MODULE* globalManager = g_pSMArch->FindModuleByName("GlobalManager");
        CERT_MODULE* farmManager = g_pSMArch->FindModuleByName("FarmManager");
        CERT_MODULE* machineManager = g_pSMArch->FindModuleByName("MachineManager");
        CERT_MODULE* certification = g_pSMArch->FindModuleByName("Certification");
        ServerBodyList* bodies = g_pSMArch->GetServerBodyList();
        for (ServerBodyList::iterator it = bodies->begin(); it != bodies->end(); ++it)
        {
            SERVER_BODY* body = *it;
            if (body->pModule == globalManager || body->pModule == farmManager ||
                body->pModule == machineManager || body->pModule == certification ||
                IsActiveState(body->nState))
                continue;
            if (!body->pMachine)
            {
                SMLog(SM_LOG_WARNING, "cannot start all servers: machine is unknown for body %d",
                      body->wID);
                return false;
            }
            SERVER_BODY* manager =
                g_pSMArch->FindServerBody(body->pMachine->wMachineManagerID);
            if (!manager || manager->nState != SC_BODY_STATE_OPERATING)
            {
                SMLog(SM_LOG_WARNING,
                      "cannot start all servers: MachineManager for body %d is not online",
                      body->wID);
                return false;
            }
        }
        return true;
    }

    bool IsCertificationProcessAlive()
    {
        if (!s_hCertificationProcess)
        {
            s_bCertificationProcessStateUnknown = false;
            return false;
        }
        const DWORD state = WaitForSingleObject(s_hCertificationProcess, 0);
        s_bCertificationProcessStateUnknown = state == WAIT_FAILED;
        if (state == WAIT_TIMEOUT)
            return true;
        if (state == WAIT_FAILED && !s_bCertificationProcessQueryErrorLogged)
        {
            s_bCertificationProcessQueryErrorLogged = true;
            SMLog(SM_LOG_FATAL, "cannot query CertificationServer process state (error %lu)",
                  GetLastError());
        }
        return false;
    }

    bool CertificationProcessUptimeSeconds(DWORD& uptime)
    {
        if (!s_hCertificationProcess)
            return false;
        FILETIME created;
        FILETIME exited;
        FILETIME kernel;
        FILETIME user;
        FILETIME now;
        if (!GetProcessTimes(s_hCertificationProcess, &created, &exited, &kernel, &user))
        {
            if (!s_bCertificationUptimeErrorLogged)
            {
                s_bCertificationUptimeErrorLogged = true;
                SMLog(SM_LOG_WARNING, "cannot query CertificationServer process uptime (error %lu)",
                      GetLastError());
            }
            return false;
        }
        GetSystemTimeAsFileTime(&now);
        ULARGE_INTEGER start;
        ULARGE_INTEGER current;
        start.LowPart = created.dwLowDateTime;
        start.HighPart = created.dwHighDateTime;
        current.LowPart = now.dwLowDateTime;
        current.HighPart = now.dwHighDateTime;
        if (current.QuadPart < start.QuadPart)
            return false;
        uptime = static_cast<DWORD>((current.QuadPart - start.QuadPart) / 10000000);
        return true;
    }

    void FlushCertificationLogLine()
    {
        while (s_dwCertificationLogLength &&
               (s_szCertificationLog[s_dwCertificationLogLength - 1] == '\r' ||
                s_szCertificationLog[s_dwCertificationLogLength - 1] == '\n'))
            --s_dwCertificationLogLength;
        s_szCertificationLog[s_dwCertificationLogLength] = '\0';
        if (s_dwCertificationLogLength)
            SMLog(SM_LOG_NOTIFY, "CertificationServer: %s", s_szCertificationLog);
        s_dwCertificationLogLength = 0;
    }

    void PumpCertificationOutput()
    {
        if (!s_hCertificationOutput)
            return;
        DWORD totalRead = 0;
        while (totalRead < 16384)
        {
            DWORD available = 0;
            if (!PeekNamedPipe(s_hCertificationOutput, NULL, 0, NULL, &available, NULL))
            {
                if (!s_bCertificationPipeErrorLogged)
                {
                    s_bCertificationPipeErrorLogged = true;
                    SMLog(SM_LOG_WARNING, "CertificationServer log pipe failed (error %lu)",
                          GetLastError());
                }
                break;
            }
            if (available == 0)
                break;
            char buffer[512];
            DWORD read = 0;
            DWORD request = available < sizeof(buffer) ? available : sizeof(buffer);
            if (request > 16384 - totalRead)
                request = 16384 - totalRead;
            if (!ReadFile(s_hCertificationOutput, buffer, request, &read, NULL))
            {
                if (!s_bCertificationPipeErrorLogged)
                {
                    s_bCertificationPipeErrorLogged = true;
                    SMLog(SM_LOG_WARNING, "cannot read CertificationServer log pipe (error %lu)",
                          GetLastError());
                }
                break;
            }
            if (read == 0)
                break;
            totalRead += read;
            for (DWORD i = 0; i < read; ++i)
            {
                if (buffer[i] == '\n' || s_dwCertificationLogLength >=
                    sizeof(s_szCertificationLog) - 1)
                    FlushCertificationLogLine();
                if (buffer[i] != '\n')
                    s_szCertificationLog[s_dwCertificationLogLength++] = buffer[i];
            }
        }
    }

    void CloseCertificationProcessHandles()
    {
        if (s_hCertificationOutput)
        {
            CloseHandle(s_hCertificationOutput);
            s_hCertificationOutput = NULL;
        }
        if (s_hCertificationStopEvent)
        {
            CloseHandle(s_hCertificationStopEvent);
            s_hCertificationStopEvent = NULL;
        }
        if (s_hCertificationProcess)
        {
            CloseHandle(s_hCertificationProcess);
            s_hCertificationProcess = NULL;
        }
        s_bCertificationStopPending = false;
        s_bCertificationStopTimeoutLogged = false;
        FlushCertificationLogLine();
    }

    void PollCertificationProcess()
    {
        PumpCertificationOutput();
        if (!s_hCertificationProcess)
            return;
        const DWORD processState = WaitForSingleObject(s_hCertificationProcess, 0);
        s_bCertificationProcessStateUnknown = processState == WAIT_FAILED;
        if (processState == WAIT_TIMEOUT || processState == WAIT_FAILED)
        {
            if (processState == WAIT_FAILED)
                IsCertificationProcessAlive();
            return;
        }
        DWORD exitCode;
        if (GetExitCodeProcess(s_hCertificationProcess, &exitCode))
        {
            s_dwCertificationExitCode = exitCode;
            s_bCertificationExitCodeAvailable = true;
            s_bCertificationProcessExited = true;
            SMLog(exitCode == 0 ? SM_LOG_NOTIFY : SM_LOG_WARNING,
                  "CertificationServer process exited with code %lu", exitCode);
        }
        else
        {
            s_bCertificationExitCodeAvailable = false;
            s_bCertificationProcessExited = true;
            SMLog(SM_LOG_FATAL, "cannot read CertificationServer exit code (error %lu)",
                  GetLastError());
        }
        CloseCertificationProcessHandles();
    }

    bool StartCertificationProcess()
    {
        bool processAlive = false;
        if (s_hCertificationProcess)
        {
            processAlive = IsCertificationProcessAlive();
            if (s_bCertificationProcessStateUnknown)
            {
                SMLog(SM_LOG_FATAL,
                      "cannot start CertificationServer while the owned process state is unknown");
                return false;
            }
            if (!processAlive)
                PollCertificationProcess();
        }
        if (IsCertificationReady())
        {
            SMLog(SM_LOG_NOTIFY, "Certification is already ready according to the live topology");
            return true;
        }
        if (processAlive)
        {
            SMLog(SM_LOG_NOTIFY, "CertificationServer process is already starting");
            return true;
        }

        std::string executable;
        std::string config;
        if (!FindCertificationExecutable(executable))
        {
            SMLog(SM_LOG_FATAL,
                  "CertificationServer executable not found; configure "
                  "CertificationServer { Executable \"...\" } in ServiceManager.cfg");
            return false;
        }
        if (!FindCertificationConfig(executable, config))
        {
            SMLog(SM_LOG_FATAL,
                  "Certification.xml not found; configure "
                  "CertificationServer { Configuration \"...\" } in ServiceManager.cfg");
            return false;
        }

        SECURITY_ATTRIBUTES security;
        security.nLength = sizeof(security);
        security.lpSecurityDescriptor = NULL;
        security.bInheritHandle = TRUE;
        HANDLE outputRead = NULL;
        HANDLE outputWrite = NULL;
        if (!CreatePipe(&outputRead, &outputWrite, &security, 0))
        {
            SMLog(SM_LOG_FATAL, "cannot create CertificationServer log pipe (error %lu)",
                  GetLastError());
            return false;
        }
        if (!SetHandleInformation(outputRead, HANDLE_FLAG_INHERIT, 0))
        {
            const DWORD error = GetLastError();
            CloseHandle(outputRead);
            CloseHandle(outputWrite);
            SMLog(SM_LOG_FATAL, "cannot secure CertificationServer log pipe (error %lu)",
                  error);
            return false;
        }

        HANDLE input = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                   &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (input == INVALID_HANDLE_VALUE)
        {
            const DWORD error = GetLastError();
            CloseHandle(outputRead);
            CloseHandle(outputWrite);
            SMLog(SM_LOG_FATAL, "cannot open NUL for CertificationServer input (error %lu)",
                  error);
            return false;
        }

        sprintf_s(s_szCertificationEvent, sizeof(s_szCertificationEvent),
                  "Local\\OpenVSRO.CertStop.%lu.%lu", GetCurrentProcessId(), GetTickCount());
        HANDLE stopEvent = CreateEventA(NULL, TRUE, FALSE, s_szCertificationEvent);
        if (!stopEvent)
        {
            const DWORD error = GetLastError();
            CloseHandle(input);
            CloseHandle(outputRead);
            CloseHandle(outputWrite);
            SMLog(SM_LOG_FATAL, "cannot create CertificationServer stop event (error %lu)",
                  error);
            return false;
        }

        char commandLine[MAX_PATH * 3];
        sprintf_s(commandLine, sizeof(commandLine), "\"%s\" \"%s\" --control-event \"%s\"",
                  executable.c_str(), config.c_str(), s_szCertificationEvent);
        STARTUPINFOA startup;
        PROCESS_INFORMATION process;
        memset(&startup, 0, sizeof(startup));
        memset(&process, 0, sizeof(process));
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = input;
        startup.hStdOutput = outputWrite;
        startup.hStdError = outputWrite;

        const BOOL created = CreateProcessA(executable.c_str(), commandLine, NULL, NULL, TRUE,
                                            CREATE_NO_WINDOW, NULL,
                                            g_pSMSetting->szCurrentDir,
                                            &startup, &process);
        CloseHandle(input);
        CloseHandle(outputWrite);
        if (!created)
        {
            const DWORD error = GetLastError();
            CloseHandle(stopEvent);
            CloseHandle(outputRead);
            s_szCertificationEvent[0] = '\0';
            SMLog(SM_LOG_FATAL, "cannot start CertificationServer (error %lu)", error);
            return false;
        }
        CloseHandle(process.hThread);
        s_hCertificationProcess = process.hProcess;
        s_hCertificationOutput = outputRead;
        s_hCertificationStopEvent = stopEvent;
        s_dwCertificationProcessID = process.dwProcessId;
        StringCchCopyA(s_szCertificationExecutable, MAX_PATH, executable.c_str());
        StringCchCopyA(s_szCertificationConfiguration, MAX_PATH, config.c_str());
        s_dwCertificationLogLength = 0;
        s_dwCertificationExitCode = 0;
        s_bCertificationProcessExited = false;
        s_bCertificationExitCodeAvailable = false;
        s_bCertificationProcessStateUnknown = false;
        s_bCertificationPipeErrorLogged = false;
        s_bCertificationProcessQueryErrorLogged = false;
        s_bCertificationUptimeErrorLogged = false;
        SMLog(SM_LOG_NOTIFY,
              "CertificationServer process created; waiting for live Certification topology state");
        return true;
    }

    bool RequestCertificationStop()
    {
        const bool processAlive = IsCertificationProcessAlive();
        if (s_bCertificationProcessStateUnknown)
        {
            SMLog(SM_LOG_FATAL,
                  "cannot stop CertificationServer because its owned process state is unknown");
            return false;
        }
        if (!processAlive || !s_hCertificationStopEvent)
        {
            if (IsCertificationReady())
                SMLog(SM_LOG_WARNING,
                      "Certification is externally managed; SMC will not terminate an "
                      "unowned process");
            else
                SMLog(SM_LOG_WARNING, "there is no SMC-owned CertificationServer process to stop");
            return false;
        }
        if (!SetEvent(s_hCertificationStopEvent))
        {
            SMLog(SM_LOG_FATAL, "cannot signal CertificationServer stop event (error %lu)",
                  GetLastError());
            return false;
        }
        s_bCertificationStopPending = true;
        s_dwCertificationStopDeadline = GetTickCount() + 30000;
        s_bCertificationStopTimeoutLogged = false;
        SMLog(SM_LOG_NOTIFY, "graceful CertificationServer stop requested");
        return true;
    }

    void UpdateDashboard()
    {
        if (!s_hDashboardList || !s_hDashboardStatus || !s_hCertificationDetails)
            return;
        const LRESULT selection = SendMessageA(s_hDashboardList, LB_GETCURSEL, 0, 0);
        if (selection != LB_ERR)
        {
            SERVER_BODY* body = reinterpret_cast<SERVER_BODY*>(
                SendMessageA(s_hDashboardList, LB_GETITEMDATA, selection, 0));
            if (body)
            {
                s_wSelectedBodyID = body->wID;
                s_bHasSelectedBody = true;
            }
        }
        SendMessageA(s_hDashboardList, LB_RESETCONTENT, 0, 0);
        ServerBodyList* bodies = g_pSMArch->GetServerBodyList();
        int online = 0;
        bool restoredSelection = false;
        for (ServerBodyList::iterator it = bodies->begin(); it != bodies->end(); ++it)
        {
            SERVER_BODY* body = *it;
            const char* state = "UNKNOWN";
            if (body->nState == SC_BODY_STATE_OPERATING)
            {
                state = "OPERATING";
                ++online;
            }
            else if (body->nState == SC_BODY_STATE_STANDBY)
            {
                state = "STANDBY";
                ++online;
            }
            else if (body->nState == SC_BODY_STATE_OFFLINE ||
                     body->nState == SC_BODY_STATE_CLOSED)
                state = "OFFLINE";
            char row[256];
            sprintf_s(row, sizeof(row), "%5u  %-22s  %-10s  %s", body->wID,
                      body->pModule ? body->pModule->szName : "(unknown)", state,
                      body->pMachine ? body->pMachine->szName : "(unknown machine)");
            const LRESULT item = SendMessageA(s_hDashboardList, LB_ADDSTRING, 0,
                                              reinterpret_cast<LPARAM>(row));
            if (item != LB_ERR && item != LB_ERRSPACE)
            {
                SendMessageA(s_hDashboardList, LB_SETITEMDATA, item,
                             reinterpret_cast<LPARAM>(body));
                if (s_bHasSelectedBody && body->wID == s_wSelectedBodyID)
                {
                    SendMessageA(s_hDashboardList, LB_SETCURSEL, item, 0);
                    restoredSelection = true;
                }
            }
        }
        CertModuleList* modules = g_pSMArch->GetModuleList();
        for (CertModuleList::iterator it = modules->begin(); it != modules->end(); ++it)
        {
            bool hasBody = false;
            for (ServerBodyList::iterator body = bodies->begin(); body != bodies->end(); ++body)
            {
                if ((*body)->pModule == *it)
                {
                    hasBody = true;
                    break;
                }
            }
            if (!hasBody)
            {
                char row[128];
                sprintf_s(row, sizeof(row), "  --  %-22s  NO BODY CONFIG", (*it)->szName);
                SendMessageA(s_hDashboardList, LB_ADDSTRING, 0,
                             reinterpret_cast<LPARAM>(row));
            }
        }
        if (!restoredSelection)
            s_bHasSelectedBody = false;
        if (bodies->empty())
            SendMessageA(s_hDashboardList, LB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>("No live topology data"));

        const bool certificationReady = IsCertificationReady();
        char status[256];
        char certificationProcess[96];
        if (IsCertificationProcessAlive())
        {
            DWORD uptime = 0;
            if (CertificationProcessUptimeSeconds(uptime))
                sprintf_s(certificationProcess, sizeof(certificationProcess),
                          "SMC-owned PID %lu, uptime %lu sec", s_dwCertificationProcessID, uptime);
            else
                sprintf_s(certificationProcess, sizeof(certificationProcess),
                          "SMC-owned PID %lu, uptime unavailable", s_dwCertificationProcessID);
        }
        else
        {
            sprintf_s(certificationProcess, sizeof(certificationProcess), "%s",
                      s_bCertificationProcessExited ? "last process exited" : "external/not owned");
        }
        if (s_bCertificationProcessExited && s_bCertificationExitCodeAvailable)
            sprintf_s(status, sizeof(status),
                      "Certification: %s (owned PID %lu, exit code %lu; topology state ignored) | "
                      "%d/%d server bodies online",
                      s_dwCertificationExitCode ? "FAILED" : "STOPPED",
                      s_dwCertificationProcessID, s_dwCertificationExitCode,
                      online, static_cast<int>(bodies->size()));
        else if (s_bCertificationProcessExited)
            sprintf_s(status, sizeof(status),
                      "Certification: EXITED (owned PID %lu, exit code unavailable; "
                      "topology state ignored) | %d/%d server bodies online",
                      s_dwCertificationProcessID, online, static_cast<int>(bodies->size()));
        else if (s_bCertificationProcessStateUnknown)
            sprintf_s(status, sizeof(status),
                      "Certification: STATE UNKNOWN (owned process query failed) | "
                      "%d/%d server bodies online",
                      online, static_cast<int>(bodies->size()));
        else if (s_bCertificationStopPending && IsCertificationProcessAlive())
            sprintf_s(status, sizeof(status),
                      "Certification: STOPPING (owned process still alive; topology %s) | "
                      "%d/%d server bodies online",
                      certificationReady ? "reports ready" : "not ready", online,
                      static_cast<int>(bodies->size()));
        else if (certificationReady)
            sprintf_s(status, sizeof(status),
                      "Certification: READY (live topology) | %s | "
                      "%d/%d server bodies online",
                      certificationProcess, online,
                      static_cast<int>(bodies->size()));
        else if (IsCertificationProcessAlive())
            sprintf_s(status, sizeof(status),
                      "Certification: STARTING/STOPPING (topology not ready) | %s | "
                      "%d/%d server bodies online",
                      certificationProcess, online, static_cast<int>(bodies->size()));
        else
            sprintf_s(status, sizeof(status),
                      "Certification: OFFLINE (topology) | %s | "
                      "%d/%d server bodies online",
                      certificationProcess, online, static_cast<int>(bodies->size()));
        SetWindowTextA(s_hDashboardStatus, status);
        char details[3 * MAX_PATH + 256];
        if (s_szCertificationExecutable[0] && s_szCertificationConfiguration[0])
            sprintf_s(details, sizeof(details),
                      "Cert executable: %s | args: \"%s\" --control-event \"%s\" | cwd: %s",
                      s_szCertificationExecutable, s_szCertificationConfiguration,
                      s_szCertificationEvent, g_pSMSetting->szCurrentDir);
        else
            sprintf_s(details, sizeof(details),
                      "Remote module PID/uptime and Server.cfg paths are not supplied by the "
                      "existing topology protocol.");
        SetWindowTextA(s_hCertificationDetails, details);
    }

    void ContinuePendingBodyRestart(CArchitectureView& architecture)
    {
        if (!s_bBodyRestartPending)
            return;
        SERVER_BODY* body = g_pSMArch->FindServerBody(s_wRestartBodyID);
        if (!body)
        {
            SMLog(SM_LOG_FATAL, "restart failed: topology no longer contains body %u",
                  s_wRestartBodyID);
            s_bBodyRestartPending = false;
            return;
        }
        if (static_cast<LONG>(GetTickCount() - s_dwBodyRestartDeadline) >= 0)
        {
            SMLog(SM_LOG_FATAL, "restart timed out waiting for body %u to stop", body->wID);
            s_bBodyRestartPending = false;
            return;
        }
        if (body->nState != SC_BODY_STATE_OFFLINE && body->nState != SC_BODY_STATE_CLOSED)
            return;
        if (architecture.IsControlLocked(body->wID))
            return;
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission revoked before restart of body %u", body->wID);
            s_bBodyRestartPending = false;
            return;
        }
        if (architecture.LaunchServer(body))
            SMLog(SM_LOG_NOTIFY, "restart launch request dispatched for body %u", body->wID);
        else
            SMLog(SM_LOG_FATAL, "restart launch request was rejected for body %u", body->wID);
        s_bBodyRestartPending = false;
    }

    void ContinuePendingOperations(CArchitectureView& architecture)
    {
        if (s_bCertificationStopPending &&
            !s_bCertificationStopTimeoutLogged &&
            static_cast<LONG>(GetTickCount() - s_dwCertificationStopDeadline) >= 0)
        {
            s_bRestartCertification = false;
            s_bCertificationStopTimeoutLogged = true;
            SMLog(SM_LOG_WARNING,
                  "CertificationServer has not exited after the graceful stop request; "
                  "no process was forcibly terminated");
        }

        if (s_bStartAllPending)
        {
            if (IsCertificationReady())
            {
                if (!AreMachineManagersReady())
                {
                    s_bStartAllPending = false;
                    return;
                }
                if (architecture.LaunchAllServers(false))
                    SMLog(SM_LOG_NOTIFY, "dependency-aware Start All requests dispatched");
                else
                    SMLog(SM_LOG_FATAL,
                          "Start All could not dispatch every request; inspect topology and "
                          "module errors before retrying");
                s_bStartAllPending = false;
            }
            else if (static_cast<LONG>(GetTickCount() - s_dwStartAllDeadline) >= 0)
            {
                SMLog(SM_LOG_FATAL,
                      "Start All timed out: Certification did not become ready in live topology");
                s_bStartAllPending = false;
            }
        }

        if (s_bStopCertificationAfterAll && AreDependentModulesOffline())
        {
            s_bStopCertificationAfterAll = false;
            RequestCertificationStop();
        }
        else if (s_bStopCertificationAfterAll &&
                 static_cast<LONG>(GetTickCount() - s_dwStopAllDeadline) >= 0)
        {
            s_bStopCertificationAfterAll = false;
            SMLog(SM_LOG_WARNING,
                  "Stop All timed out: dependent server bodies did not report offline; "
                  "Certification was left running");
        }

        if (s_bRestartCertification &&
            static_cast<LONG>(GetTickCount() - s_dwRestartDeadline) >= 0)
        {
            SMLog(SM_LOG_FATAL,
                  "Certification restart timed out; no process was forcibly terminated");
            s_bRestartCertification = false;
        }
        else if (s_bRestartCertification && !IsCertificationProcessAlive())
        {
            if (!IsCertificationReady())
            {
                s_bRestartCertification = false;
                StartCertificationProcess();
            }
        }

        ContinuePendingBodyRestart(architecture);
    }

    void ResizeControlCenter(int width, int height, CArchitectureView& architecture)
    {
        const int margin = 4;
        const int buttonHeight = 24;
        const int buttonWidth = width > 6 * margin ? (width - 6 * margin) / 5 : 1;
        HWND buttons[] =
        {
            s_hStartAllButton, s_hStopAllButton, s_hCertStartButton,
            s_hCertStopButton, s_hCertRestartButton
        };
        for (int i = 0; i < 5; ++i)
        {
            if (buttons[i])
                MoveWindow(buttons[i], margin + i * (buttonWidth + margin), margin,
                           buttonWidth, buttonHeight, TRUE);
        }
        HWND selectedButtons[] =
        {
            s_hSelectedStartButton, s_hSelectedStopButton,
            s_hSelectedRestartButton, s_hRefreshButton
        };
        const int selectedWidth = width > 5 * margin ? (width - 5 * margin) / 4 : 1;
        for (int i = 0; i < 4; ++i)
        {
            if (selectedButtons[i])
                MoveWindow(selectedButtons[i], margin + i * (selectedWidth + margin),
                           buttonHeight + 2 * margin, selectedWidth, buttonHeight, TRUE);
        }
        if (s_hDashboardStatus)
            MoveWindow(s_hDashboardStatus, margin, 2 * buttonHeight + 3 * margin,
                       width - 2 * margin, 22, TRUE);
        if (s_hCertificationDetails)
            MoveWindow(s_hCertificationDetails, margin, 2 * buttonHeight + 3 * margin + 22,
                       width - 2 * margin, 22, TRUE);
        const int listTop = 2 * buttonHeight + 5 * margin + 44;
        const int listHeight = height > listTop + 90 ? 90 : (height > listTop ? height - listTop : 0);
        if (s_hDashboardList)
            MoveWindow(s_hDashboardList, margin, listTop, width - 2 * margin, listHeight, TRUE);
        // The architecture canvas remains the primary view below the live module dashboard.
        if (architecture.m_hWnd)
        {
            const int architectureHeight =
                height - listTop - listHeight - margin > 0
                    ? height - listTop - listHeight - margin : 0;
            MoveWindow(architecture.m_hWnd, 0, listTop + listHeight + margin,
                       width, architectureHeight, TRUE);
        }
    }
}

// Error texts of the answers, by error code (1..; the original indexes them with code - 1).
// BUG(SMCSC-005): the codes are not checked; 0 or a code past the table reads the neighbouring
// data as the text pointer.
// 0x1005A360: launch (0xB006).
static const char* const s_apszLaunchError[] =
{
    "invalid module id",
    "invalid path : create process failed",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A370: shutdown (0xB007).
static const char* const s_apszShutdownError[] =
{
    "invalid module id",
    "cannot find process",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A380: shutdown of a game server (0xB308).
static const char* const s_apszShutdownSaveError[] =
{
    "invalid module id",
    "cannot find process",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A390: start / stop service (0xB008).
static const char* const s_apszServiceError[] =
{
    "relaymsg failed",
    "invalid server",
    "abnormal condition",
};
// 0x1005A39C: the service operations (1 start, 2 stop).
static const char* const s_apszServiceOperation[] =
{
    "START_SERVICE",
    "STOP_SERVICE",
};

// 0x10011060
CServerControlWindow::CServerControlWindow()
{
}

// 0x100110E0
CServerControlWindow::~CServerControlWindow()
{
    // Closing these handles does not terminate a CertificationServer that is already running.
    if (s_hCertificationOutput)
        CloseHandle(s_hCertificationOutput);
    if (s_hCertificationStopEvent)
        CloseHandle(s_hCertificationStopEvent);
    if (s_hCertificationProcess)
        CloseHandle(s_hCertificationProcess);
    s_hCertificationOutput = NULL;
    s_hCertificationStopEvent = NULL;
    s_hCertificationProcess = NULL;
    s_hStartAllButton = NULL;
    s_hStopAllButton = NULL;
    s_hCertStartButton = NULL;
    s_hCertStopButton = NULL;
    s_hCertRestartButton = NULL;
    s_hSelectedStartButton = NULL;
    s_hSelectedStopButton = NULL;
    s_hSelectedRestartButton = NULL;
    s_hRefreshButton = NULL;
    s_hDashboardStatus = NULL;
    s_hCertificationDetails = NULL;
    s_hDashboardList = NULL;
    s_bStartAllPending = false;
    s_bStopCertificationAfterAll = false;
    s_bCertificationStopPending = false;
    s_bCertificationStopTimeoutLogged = false;
    s_bRestartCertification = false;
}

// 0x10011140
bool CServerControlWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!RegisterWindowClass(hInstance, "ServerControlWindow"))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "ServerControlWindow", "ServerControlWindow",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;
    if (!m_ArchView.Create(hInstance, m_hWnd))
        return false;
    HFONT font = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    s_hStartAllButton = CreateWindowExA(0, "BUTTON", "Start All", WS_CHILD | WS_VISIBLE |
                                        WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, m_hWnd,
                                        reinterpret_cast<HMENU>(SC_START_ALL_BUTTON),
                                        hInstance, NULL);
    s_hStopAllButton = CreateWindowExA(0, "BUTTON", "Stop All", WS_CHILD | WS_VISIBLE |
                                       WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, m_hWnd,
                                       reinterpret_cast<HMENU>(SC_STOP_ALL_BUTTON),
                                       hInstance, NULL);
    s_hCertStartButton = CreateWindowExA(0, "BUTTON", "Start Cert", WS_CHILD | WS_VISIBLE |
                                         WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, m_hWnd,
                                         reinterpret_cast<HMENU>(SC_CERT_START_BUTTON),
                                         hInstance, NULL);
    s_hCertStopButton = CreateWindowExA(0, "BUTTON", "Stop Cert", WS_CHILD | WS_VISIBLE |
                                        WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, m_hWnd,
                                        reinterpret_cast<HMENU>(SC_CERT_STOP_BUTTON),
                                        hInstance, NULL);
    s_hCertRestartButton = CreateWindowExA(0, "BUTTON", "Restart Cert", WS_CHILD | WS_VISIBLE |
                                           WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0, m_hWnd,
                                           reinterpret_cast<HMENU>(SC_CERT_RESTART_BUTTON),
                                           hInstance, NULL);
    s_hSelectedStartButton = CreateWindowExA(0, "BUTTON", "Start Selected",
                                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                             0, 0, 0, 0, m_hWnd,
                                             reinterpret_cast<HMENU>(SC_SELECTED_START_BUTTON),
                                             hInstance, NULL);
    s_hSelectedStopButton = CreateWindowExA(0, "BUTTON", "Stop Selected",
                                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                            0, 0, 0, 0, m_hWnd,
                                            reinterpret_cast<HMENU>(SC_SELECTED_STOP_BUTTON),
                                            hInstance, NULL);
    s_hSelectedRestartButton = CreateWindowExA(0, "BUTTON", "Restart Selected",
                                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                               0, 0, 0, 0, m_hWnd,
                                               reinterpret_cast<HMENU>(SC_SELECTED_RESTART_BUTTON),
                                               hInstance, NULL);
    s_hRefreshButton = CreateWindowExA(0, "BUTTON", "Refresh",
                                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                       0, 0, 0, 0, m_hWnd,
                                       reinterpret_cast<HMENU>(SC_REFRESH_BUTTON),
                                       hInstance, NULL);
    s_hDashboardStatus = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_LEFT,
                                         0, 0, 0, 0, m_hWnd, NULL, hInstance, NULL);
    s_hCertificationDetails = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_LEFT,
                                              0, 0, 0, 0, m_hWnd, NULL, hInstance, NULL);
    s_hDashboardList = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                                       WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT |
                                       LBS_HASSTRINGS, 0, 0, 0, 0, m_hWnd, NULL, hInstance, NULL);
    if (!s_hStartAllButton || !s_hStopAllButton || !s_hCertStartButton ||
        !s_hCertStopButton || !s_hCertRestartButton || !s_hSelectedStartButton ||
        !s_hSelectedStopButton || !s_hSelectedRestartButton || !s_hRefreshButton ||
        !s_hDashboardStatus || !s_hCertificationDetails ||
        !s_hDashboardList)
    {
        SMLog(SM_LOG_FATAL, "cannot create the native SMC control center controls");
        return false;
    }
    HWND controls[] =
    {
        s_hStartAllButton, s_hStopAllButton, s_hCertStartButton,
        s_hCertStopButton, s_hCertRestartButton, s_hSelectedStartButton,
        s_hSelectedStopButton, s_hSelectedRestartButton, s_hRefreshButton,
        s_hDashboardStatus, s_hCertificationDetails, s_hDashboardList
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i)
        SendMessageA(controls[i], WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    InsertMsgHandler(WM_ERASEBKGND, &CServerControlWindow::OnEraseBkgnd);
    InsertMsgHandler(WM_SIZE, &CServerControlWindow::OnSize);
    InsertMsgHandler(WM_TIMER, &CServerControlWindow::OnTimer);
    InsertCommandHandler(SC_START_ALL_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_STOP_ALL_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_CERT_START_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_CERT_STOP_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_CERT_RESTART_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_SELECTED_START_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_SELECTED_STOP_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_SELECTED_RESTART_BUTTON, &CServerControlWindow::OnCommand);
    InsertCommandHandler(SC_REFRESH_BUTTON, &CServerControlWindow::OnCommand);

    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[SC_OP_FACULTY_ACK] = &CServerControlWindow::OnFacultyAck;
    m_aHandler[SC_OP_SERVER_STATUS] = &CServerControlWindow::OnServerStatus;
    m_aHandler[SC_OP_LAUNCH_ACK] = &CServerControlWindow::OnLaunchAck;
    m_aHandler[SC_OP_SHUTDOWN_ACK] = &CServerControlWindow::OnShutdownAck;
    m_aHandler[SC_OP_SHUTDOWN_SAVE_ACK] = &CServerControlWindow::OnShutdownSaveAck;
    m_aHandler[SC_OP_SERVICE_ACK] = &CServerControlWindow::OnServiceAck;
    m_aHandler[SC_OP_MACHINE_STATUS_ACK] = &CServerControlWindow::OnMachineStatusAck;
    m_aHandler[SC_OP_REFRESH_ARTICLE_ACK] = &CServerControlWindow::OnRefreshArticleAck;
    m_aHandler[SC_OP_REFRESH_FRANCHISE_IP_ACK] = &CServerControlWindow::OnRefreshFranchiseIPAck;
    m_aHandler[SC_OP_CHANGE_SHARD_DATA_ACK] = &CServerControlWindow::OnChangeShardDataAck;
    m_aHandler[SC_OP_QUERY_SHARD_SERVICE_ACK] = &CServerControlWindow::OnQueryShardServiceAck;
    m_aHandler[SC_OP_SET_SHARD_SERVICE_ACK] = &CServerControlWindow::OnSetShardServiceAck;
    m_aHandler[SC_OP_SUSPECTED_USER_ACK] = &CServerControlWindow::OnSuspectedUserAck;

    SetTimer(m_hWnd, SC_PING_TIMER_ID, SC_PING_TIMER_ELAPSE, NULL);
    if (!SetTimer(m_hWnd, SC_CONTROL_TIMER_ID, SC_CONTROL_TIMER_ELAPSE, NULL))
    {
        SMLog(SM_LOG_FATAL, "cannot create the SMC control-center monitor timer (error %lu)",
              GetLastError());
        KillTimer(m_hWnd, SC_PING_TIMER_ID);
        return false;
    }
    if (!SetTimer(m_hWnd, SC_PIPE_TIMER_ID, SC_PIPE_TIMER_ELAPSE, NULL))
    {
        SMLog(SM_LOG_FATAL, "cannot create the SMC log pump timer (error %lu)", GetLastError());
        KillTimer(m_hWnd, SC_PING_TIMER_ID);
        KillTimer(m_hWnd, SC_CONTROL_TIMER_ID);
        return false;
    }
    g_pSMNet->SendMsg(g_pSMNet->AllocMsg(SC_OP_QUERY_SHARD_SERVICE_REQ));
    RECT client;
    GetClientRect(m_hWnd, &client);
    ResizeControlCenter(client.right - client.left, client.bottom - client.top, m_ArchView);
    UpdateDashboard();
    return true;
}

// 0x10011330
bool CServerControlWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SC_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, pMassive);
        return true;
    }
    if (pMassive)
    {
        PFN_SC_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10011320
LRESULT CServerControlWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x100112D0
LRESULT CServerControlWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    ResizeControlCenter(rc.right - rc.left, rc.bottom - rc.top, m_ArchView);
    return 0;
}

LRESULT CServerControlWindow::OnCommand(WPARAM wParam, LPARAM /*lParam*/)
{
    if (HIWORD(wParam) != BN_CLICKED)
        return 0;
    const WORD command = LOWORD(wParam);
    if (s_bStopAllStarting)
    {
        SMLog(SM_LOG_WARNING, "Stop All is in progress");
        return 0;
    }
    if (command == SC_REFRESH_BUTTON)
    {
        OnTimer(SC_PING_TIMER_ID, 0);
        UpdateDashboard();
        SMLog(SM_LOG_NOTIFY, "server topology refresh requested");
        return 0;
    }
    if (command == SC_SELECTED_START_BUTTON ||
        command == SC_SELECTED_STOP_BUTTON ||
        command == SC_SELECTED_RESTART_BUTTON)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return 0;
        }
        if (s_bStartAllPending || s_bStopCertificationAfterAll || s_bRestartCertification ||
            s_bCertificationStopPending || s_bBodyRestartPending)
        {
            SMLog(SM_LOG_WARNING, "another server control operation is pending");
            return 0;
        }
        SERVER_BODY* body = GetSelectedBody();
        if (!body || !body->pModule)
        {
            SMLog(SM_LOG_WARNING, "select a server body first");
            return 0;
        }
        if (IsCertificationBody(body))
        {
            const WORD certCommand = command == SC_SELECTED_START_BUTTON
                                         ? SC_CERT_START_BUTTON
                                         : command == SC_SELECTED_STOP_BUTTON
                                               ? SC_CERT_STOP_BUTTON
                                               : SC_CERT_RESTART_BUTTON;
            return OnCommand(certCommand, 0);
        }
        if (!body->pMachine)
        {
            SMLog(SM_LOG_FATAL, "cannot control body %u: topology has no machine assignment",
                  body->wID);
            return 0;
        }
        if (IsProtectedControlModule(body))
        {
            SMLog(SM_LOG_WARNING,
                  "the selected control-plane module cannot be managed through its own route");
            return 0;
        }
        if (command == SC_SELECTED_START_BUTTON)
        {
            if (MessageBoxA(m_hWnd, "Start the selected server body?", "Start Server",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                return 0;
            if (m_ArchView.LaunchServer(body))
                SMLog(SM_LOG_NOTIFY, "launch request dispatched for body %u; awaiting topology",
                      body->wID);
            return 0;
        }
        if (s_bBodyRestartPending)
        {
            SMLog(SM_LOG_WARNING, "a selected-body restart is already pending");
            return 0;
        }
        if (command == SC_SELECTED_STOP_BUTTON)
        {
            if (MessageBoxA(m_hWnd, "Stop the selected server body?", "Stop Server",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                return 0;
            const bool wasLocked = m_ArchView.IsControlLocked(body->wID);
            m_ArchView.ShutdownServer(body, FALSE);
            if (!wasLocked && m_ArchView.IsControlLocked(body->wID))
                SMLog(SM_LOG_NOTIFY, "shutdown request dispatched for body %u", body->wID);
            return 0;
        }
        if (MessageBoxA(m_hWnd, "Restart the selected server body?", "Restart Server",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return 0;
        if (body->nState == SC_BODY_STATE_OFFLINE || body->nState == SC_BODY_STATE_CLOSED)
        {
            if (m_ArchView.LaunchServer(body))
                SMLog(SM_LOG_NOTIFY, "launch request dispatched for body %u", body->wID);
            return 0;
        }
        if (!IsActiveState(body->nState))
        {
            SMLog(SM_LOG_WARNING, "cannot restart body %u while its topology state is transitional",
                  body->wID);
            return 0;
        }
        if (m_ArchView.IsControlLocked(body->wID))
        {
            SMLog(SM_LOG_WARNING, "body %u is already under control", body->wID);
            return 0;
        }
        m_ArchView.ShutdownServer(body, FALSE);
        if (!m_ArchView.IsControlLocked(body->wID))
        {
            SMLog(SM_LOG_FATAL, "restart stop request was not accepted for body %u", body->wID);
            return 0;
        }
        s_wRestartBodyID = body->wID;
        s_dwBodyRestartDeadline = GetTickCount() + 120000;
        s_bBodyRestartPending = true;
        SMLog(SM_LOG_NOTIFY, "restart waiting for body %u to report offline", body->wID);
        return 0;
    }
    if (command == SC_START_ALL_BUTTON)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return 0;
        }
        if (s_bStartAllPending || s_bStopCertificationAfterAll || s_bRestartCertification ||
            s_bCertificationStopPending || s_bBodyRestartPending)
        {
            SMLog(SM_LOG_WARNING, "another Start All/Stop All/Certification operation is pending");
            return 0;
        }
        if (MessageBoxA(m_hWnd, "Start all server processes after dependencies are ready?",
                        "Start All", MB_YESNO | MB_ICONQUESTION) != IDYES)
            return 0;
        if (IsCertificationReady())
        {
            if (!AreMachineManagersReady())
                return 0;
            if (!m_ArchView.LaunchAllServers(false))
                SMLog(SM_LOG_FATAL,
                      "Start All could not dispatch every request; inspect topology and "
                      "module errors before retrying");
        }
        else if (StartCertificationProcess())
        {
            s_bStartAllPending = true;
            s_dwStartAllDeadline = GetTickCount() + 120000;
            SMLog(SM_LOG_NOTIFY,
                  "Start All is waiting for Certification's live topology state");
        }
        return 0;
    }
    if (command == SC_STOP_ALL_BUTTON)
    {
        if (s_bRestartCertification || s_bCertificationStopPending || s_bBodyRestartPending ||
            s_bStopCertificationAfterAll)
        {
            SMLog(SM_LOG_WARNING, "Stop All cannot overlap a Certification stop/restart request");
            return 0;
        }
        s_bStopAllStarting = true;
        const bool accepted = m_ArchView.ShutdownAllServers(true);
        s_bStopAllStarting = false;
        if (accepted)
        {
            s_bStartAllPending = false;
            s_bStopCertificationAfterAll = true;
            s_dwStopAllDeadline = GetTickCount() + 120000;
            SMLog(SM_LOG_NOTIFY,
                  "Stop All requests dispatched; Certification will stop after dependent "
                  "server bodies are offline");
        }
        return 0;
    }
    if (command == SC_CERT_START_BUTTON)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return 0;
        }
        if (s_bCertificationStopPending)
            SMLog(SM_LOG_WARNING, "Certification stop is still pending");
        else if (!s_bRestartCertification)
            StartCertificationProcess();
        return 0;
    }
    if (command == SC_CERT_STOP_BUTTON)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return 0;
        }
        if (s_bRestartCertification)
        {
            SMLog(SM_LOG_WARNING, "Certification restart is already pending");
            return 0;
        }
        if (!AreDependentModulesOffline())
        {
            SMLog(SM_LOG_WARNING,
                  "Certification cannot be stopped while dependent server bodies are online");
            return 0;
        }
        if (MessageBoxA(m_hWnd, "Gracefully stop the SMC-owned CertificationServer?",
                        "Stop Certification", MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            s_bStartAllPending = false;
            s_bStopCertificationAfterAll = false;
            RequestCertificationStop();
        }
        return 0;
    }
    if (command == SC_CERT_RESTART_BUTTON)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return 0;
        }
        if (!AreDependentModulesOffline())
        {
            SMLog(SM_LOG_WARNING,
                  "Certification cannot be restarted while dependent server bodies are online");
            return 0;
        }
        if (s_bStartAllPending || s_bStopCertificationAfterAll || s_bRestartCertification ||
            s_bCertificationStopPending || s_bBodyRestartPending)
        {
            SMLog(SM_LOG_WARNING, "Certification cannot restart while another control action is pending");
            return 0;
        }
        if (!IsCertificationProcessAlive())
        {
            SMLog(SM_LOG_WARNING,
                  "Certification restart is unavailable: the process is not owned by this SMC");
            return 0;
        }
        if (MessageBoxA(m_hWnd, "Gracefully restart the SMC-owned CertificationServer?",
                        "Restart Certification", MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            s_bRestartCertification = RequestCertificationStop();
            s_dwRestartDeadline = GetTickCount() + 120000;
        }
        return 0;
    }
    return 0;
}

// 0x10011410
LRESULT CServerControlWindow::OnTimer(WPARAM wParam, LPARAM /*lParam*/)
{
    if (wParam == SC_CONTROL_TIMER_ID)
    {
        PollCertificationProcess();
        if (!s_bStopAllStarting)
            ContinuePendingOperations(m_ArchView);
        UpdateDashboard();
        return 0;
    }
    if (wParam == SC_PIPE_TIMER_ID)
    {
        PumpCertificationOutput();
        return 0;
    }
    CERT_MODULE* pGlobalManager;
    CERT_MODULE* pCertification;
    CERT_MODULE* pMachineManager;

    // Ping every running body but the division's own servers; a body that is not running has
    // no ping pending.
    ServerBodyList* pBodyList = g_pSMArch->GetServerBodyList();
    for (ServerBodyList::iterator it = pBodyList->begin(); it != pBodyList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        pGlobalManager = g_pSMArch->FindModuleByName("GlobalManager");
        if (pBody->pModule == pGlobalManager)
            continue;
        pCertification = g_pSMArch->FindModuleByName("Certification");
        if (pBody->pModule == pCertification)
            continue;
        pMachineManager = g_pSMArch->FindModuleByName("MachineManager");
        if (pBody->pModule == pMachineManager)
            continue;
        if (pBody->nState == SC_BODY_STATE_OPERATING || pBody->nState == SC_BODY_STATE_STANDBY)
        {
            ++g_pSMArch->GetServerFaculty(pBody->wID)->wPending;
            CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_FACULTY_REQ);
            *pMsg << pBody->wID;
            g_pSMNet->SendMsg(pMsg);
        }
        else
        {
            g_pSMArch->GetServerFaculty(pBody->wID)->wPending = 0;
        }
    }

    // The figures of every machine whose MachineManager runs.
    CertMachineList* pMachineList = g_pSMArch->GetMachineList();
    for (CertMachineList::iterator it = pMachineList->begin(); it != pMachineList->end(); ++it)
    {
        SERVER_BODY* pManager = g_pSMArch->FindServerBody((*it)->wMachineManagerID);
        if (!pManager)
            continue;
        if (pManager->nState == SC_BODY_STATE_OPERATING ||
            pManager->nState == SC_BODY_STATE_STANDBY)
        {
            CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_MACHINE_STATUS_REQ);
            *pMsg << pManager->wID;
            g_pSMNet->SendMsg(pMsg);
        }
    }
    Redraw(RDW_INVALIDATE);
    return 0;
}

// 0x10011380: {BYTE result, WORD body, DWORD ms when result 1}.
void CServerControlWindow::OnFacultyAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    *pMsg >> wBodyID;
    if (byResult == SC_RESULT_OK)
    {
        DWORD dwResponseTime;
        *pMsg >> dwResponseTime;
        m_ArchView.OnFacultyAck(wBodyID, dwResponseTime);
    }
}

// 0x10011640: a body changed state (the console has updated the architecture already).
void CServerControlWindow::OnServerStatus(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    m_ArchView.LaunchPendingGameServers();
    Redraw(RDW_INVALIDATE);
}

// 0x10011660: {BYTE 1, WORD body} or {BYTE 2, BYTE error, WORD body}.
void CServerControlWindow::OnLaunchAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "launch server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "launch server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, s_apszLaunchError[byError - 1]);
        else
            SMLog(SM_LOG_FATAL, "launch server failed : ^3%d - ^2%s", wBodyID,
                  s_apszLaunchError[byError - 1]);
    }
}

// 0x100117C0: as the launch answer.
void CServerControlWindow::OnShutdownAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, s_apszShutdownError[byError - 1]);
        else
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d - ^2%s", wBodyID,
                  s_apszShutdownError[byError - 1]);
    }
}

// 0x10011920: as the launch answer (the texts of the shutdown).
void CServerControlWindow::OnShutdownSaveAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, s_apszShutdownSaveError[byError - 1]);
        else
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d - ^2%s", wBodyID,
                  s_apszShutdownSaveError[byError - 1]);
    }
}

// 0x10011A80: {BYTE result, BYTE error, BYTE operation, WORD body}.
void CServerControlWindow::OnServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    BYTE byError;
    BYTE byOperation;
    WORD wBodyID;
    *pMsg >> byResult;
    *pMsg >> byError;
    *pMsg >> byOperation;
    *pMsg >> wBodyID;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    const char* pszOperation = s_apszServiceOperation[byOperation - 1];
    if (byResult == SC_RESULT_OK)
    {
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "operate [%s] success : ^3%d:^4%s", pszOperation, wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "operate [%s] success : ^3%d", pszOperation, wBodyID);
    }
    else
    {
        const char* pszError = s_apszServiceError[byError - 1];
        if (pBody)
            SMLog(SM_LOG_FATAL, "operate [%s] failed : ^3%d:^4%s - ^2%s", pszOperation, wBodyID,
                  pBody->pModule->szName, pszError);
        else
            SMLog(SM_LOG_FATAL, "operate [%s] failed : ^3%d - ^2%s", pszOperation, wBodyID,
                  pszError);
    }
}

// 0x10011BF0: {BYTE 1, WORD MachineManager, DWORD figures[8]} or {BYTE 2, BYTE error, WORD
// MachineManager}.
void CServerControlWindow::OnMachineStatusAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        // BUG(SMCSC-005): an unknown body is dereferenced (here and below).
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        switch (byError)
        {
        case 1:
            SMLog(SM_LOG_FATAL,
                  "cannot query machine status : ^4%s - ^2invalid machine manager",
                  pBody->pMachine->szName);
            break;
        case 2:
            SMLog(SM_LOG_FATAL, "cannot query machine status : ^4%s - ^2relaymsg",
                  pBody->pMachine->szName);
            break;
        case 3:
            SMLog(SM_LOG_FATAL,
                  "cannot query machine status : ^4%s - ^machine manager internal error",
                  pBody->pMachine->szName);
            break;
        }
        return;
    }
    *pMsg >> wBodyID;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    SM_MACHINE_STATUS* pStatus = g_pSMArch->GetMachineStatus(pBody->pMachine->dwID);
    for (int i = 0; i < 8; ++i)
        *pMsg >> pStatus->adw[i];
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x10011E30: {WORD GatewayServer, BYTE result}.
void CServerControlWindow::OnRefreshArticleAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    WORD wBodyID;
    BYTE byResult;
    *pMsg >> wBodyID;
    *pMsg >> byResult;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    if (!pBody)
        return;
    if (byResult == SC_RESULT_OK)
        SMLog(SM_LOG_NOTIFY, "article refreshed : ^3%d:^4%s", wBodyID, pBody->pModule->szName);
    else
        SMLog(SM_LOG_FATAL, "article refresh failed!!!! : ^3%d:^4%s", wBodyID,
              pBody->pModule->szName);
}

// 0x10011EE0: {BYTE result, DWORD count when 1}.
void CServerControlWindow::OnRefreshFranchiseIPAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult != SC_RESULT_OK)
    {
        SMLog(SM_LOG_FATAL, "franchise ip data refreshed failed!!");
        return;
    }
    DWORD dwCount;
    *pMsg >> dwCount;
    SMLog(SM_LOG_NOTIFY, "franchise ip data refreshed success: ^4%d^0", dwCount);
}

// 0x10011F60: {BYTE 2} or {BYTE result, WORD shard, BYTE 0, string name} /
// {..., BYTE 1, WORD max user}.
void CServerControlWindow::OnChangeShardDataAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "change shard data failed !!!!");
        return;
    }
    WORD wShardID;
    BYTE byChange;
    *pMsg >> wShardID;
    *pMsg >> byChange;
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (!pShard)
    {
        pMsg->SkipRemaining();
        SMLog(SM_LOG_FATAL, "change shard data changed .. but invalid shard id (");
        return;
    }
    if (byChange)
    {
        WORD wMaxUser;
        *pMsg >> wMaxUser;
        SMLog(SM_LOG_NOTIFY, "shard [^2%s^0] max user changed : ^4%d^0 -> ^2%d",
              pShard->szName, pShard->w548, wMaxUser);
        pShard->w548 = wMaxUser;
    }
    else
    {
        std::string strName;
        *pMsg >> strName;
        SMLog(SM_LOG_NOTIFY, "shard [^2%s^0] name changed : ^4%s^0 -> ^2%s",
              pShard->szName, pShard->szName, strName.c_str());
        strcpy_s(pShard->szName, 32, strName.c_str());
        m_ArchView.RefreshShardTitles();
    }
}

// 0x10012170: {BYTE 2} or {BYTE result, (BYTE 1, WORD shard, BYTE type)..., BYTE 0}.
void CServerControlWindow::OnQueryShardServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "query shard service type failed...");
        return;
    }
    BYTE byMore;
    *pMsg >> byMore;
    while (byMore)
    {
        WORD wShardID;
        BYTE byType;
        *pMsg >> wShardID;
        *pMsg >> byType;
        *pMsg >> byMore;
        g_pSMArch->SetShardServiceType(wShardID, byType);
    }
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x100123F0: {BYTE 2} or {BYTE result, WORD shard, BYTE type}.
void CServerControlWindow::OnSetShardServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "change shard service type failed...");
        return;
    }
    WORD wShardID;
    BYTE byType;
    *pMsg >> wShardID;
    *pMsg >> byType;
    // BUG(SMCSC-005): an unknown shard gives the name at NULL + 4.
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    SMLog(SM_LOG_NOTIFY, "change shard service type success : %s", pShard->szName);
    g_pSMArch->SetShardServiceType(wShardID, byType);
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x100124D0 (0x8014 of the shard manager): {DWORD result, WORD shard, DWORD command,
// DWORD count, DWORD JID...}.
void CServerControlWindow::OnSuspectedUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    DWORD dwResult;
    WORD wShardID;
    DWORD dwCommand;
    DWORD dwCount;
    *pMsg >> dwResult;
    *pMsg >> wShardID;
    *pMsg >> dwCommand;
    *pMsg >> dwCount;
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (!pShard)
    {
        SMLog(SM_LOG_FATAL, "Not found [ %d ]Shard!!", wShardID);
        return;
    }
    if (dwResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "Failed to Investigate suspect user!! [ %d ]%s Command[ %d ]",
              wShardID, pShard->szName, dwCommand);
        return;
    }
    std::string strCommand;
    switch (dwCommand)
    {
    case SC_SUSPECTED_USER_REGISTER:
        strCommand.assign("Register", 8);
        break;
    case SC_SUSPECTED_USER_UNREGISTER:
        strCommand.assign("Unregister", 10);
        break;
    case SC_SUSPECTED_USER_SHOW:
        strCommand.assign("Show Registered", 15);
        break;
    }
    std::string strList;
    for (DWORD i = 0; i < dwCount; ++i)
    {
        DWORD dwJID;
        *pMsg >> dwJID;
        char szJID[32];
        sprintf_s(szJID, sizeof(szJID), "%d", dwJID);
        strList.append(szJID, strlen(szJID));
        strList.append(", ", 2);
    }
    SMLog(SM_LOG_FATAL, "[ %d ]%s ==> %s suspect user count[ %d ] : %s", wShardID,
          pShard->szName, strCommand.c_str(), dwCount, strList.c_str());
}
