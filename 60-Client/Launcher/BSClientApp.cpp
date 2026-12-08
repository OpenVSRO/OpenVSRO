#include "StdAfx.h"

#include "BSClientApp.h"

#include <winsock2.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <tlhelp32.h>

#include "BSClientDlg.h"
#include "Launcher/Net/ClientNet.h"
#include "GFXFileManager/GFXFileManager.h"
#include "LauncherConfig.h"
#include "BSLib/PoolStl.h"

CBSClientApp theApp;

char g_szLauncherDir[MAX_PATH];

BEGIN_MESSAGE_MAP(CBSClientApp, CWinApp)
    ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()

CBSClientApp::CBSClientApp()
{
    m_pMediaPk2 = NULL;
}

BOOL CBSClientApp::InitInstance()
{
    AfxEnableControlContainer();
    srand((unsigned int)time(NULL));

    WSADATA wsaData;
    int nError = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (nError)
    {
        char szMessage[128];
        sprintf_s(szMessage, sizeof(szMessage),
                  "Initializing Network Library failed..[ error_code(%d) ] \n Now Silkroad Online "
                  "Launcher is closing..",
                  nError);
        ::MessageBoxA(NULL, szMessage, "Silkroad Online", MB_ICONHAND);
        return FALSE;
    }

    m_Snapshot.hRequest = CreateEventA(NULL, FALSE, FALSE, "SnapShot_Req");
    m_Snapshot.hAck = CreateEventA(NULL, FALSE, FALSE, "SnapShot_Ack");

    if (!LoadMediaPk2())
        return FALSE;
    LoadServiceType(m_pMediaPk2);

    if (g_nServiceType == SERVICE_TAIWAN)
    {
        // The agreement dialog opens Media.pk2 itself to read its text.
        ReleaseMediaPk2();
        if (m_dlgAgreement.DoModal() != IDOK || m_dlgAgreement.m_nAgree != 1)
            return FALSE;
        if (!LoadMediaPk2())
            return FALSE;
    }

    LoadRefResources(m_pMediaPk2);
    LoadRefLinkUrl(m_pMediaPk2);
    ReleaseMediaPk2();

    CBSClientDlg* pDlg = new CBSClientDlg(NULL);
    m_pMainWnd = pDlg;
    pDlg->Create(CBSClientDlg::IDD, NULL);
    pDlg->CenterWindow(NULL);
    pDlg->ShowWindow(SW_SHOW);
    ::UpdateWindow(pDlg->m_hWnd);
    return TRUE;
}

int CBSClientApp::ExitInstance()
{
    CWnd* pMainWnd = m_pMainWnd;
    g_pClientNet->Shutdown();
    if (pMainWnd)
        delete pMainWnd;
    ReleaseMediaPk2();
    WSACleanup();
    return CWinApp::ExitInstance();
}

BOOL CBSClientApp::LoadMediaPk2()
{
    char szPath[MAX_PATH];
    char szDrive[_MAX_DRIVE];
    char szDir[_MAX_DIR];
    GetModuleFileNameA(NULL, szPath, MAX_PATH);
    _splitpath_s(szPath, szDrive, sizeof(szDrive), szDir, sizeof(szDir), NULL, 0, NULL, 0);
    _makepath_s(szPath, sizeof(szPath), szDrive, szDir, NULL, NULL);
    size_t nLength = strlen(szPath);
    if (szPath[nLength - 1] == '\\')
        szPath[nLength - 1] = 0;

    char szExeDir[MAX_PATH];
    memset(szExeDir, 0, sizeof(szExeDir));
    strcpy_s(szExeDir, sizeof(szExeDir), szPath);
    if (strlen(szExeDir) == 0)
        return FALSE;

    char szMediaPk2[MAX_PATH];
    char szDll[MAX_PATH];
    _makepath_s(szMediaPk2, sizeof(szMediaPk2), NULL, szExeDir, "Media", "pk2");
    _makepath_s(szDll, sizeof(szDll), NULL, szExeDir, "GFXFileManager", "dll");

    if (!m_FileManager.LoadDll(LString(szDll, strlen(szDll))))
    {
        ::MessageBoxA(NULL,
                    " Couldn't find FileManager.dll \n Now Silkroad Online Launcher is closing..",
                    "Silkroad Online", MB_ICONHAND);
        return FALSE;
    }

    m_pMediaPk2 = m_FileManager.CreateObject(LString(szMediaPk2, strlen(szMediaPk2)), 1, 0,
                                             (DWORD)(DWORD_PTR)&PackCallback,
                                             LAUNCHER_PACK_KEY);
    if (m_pMediaPk2 == NULL)
    {
        ::MessageBoxA(NULL,
                    " Media.pk2 file is damaged. \n Now Silkroad Online Launcher is closing..",
                    "Silkroad Online", MB_ICONHAND);
        return FALSE;
    }
    return TRUE;
}

void CBSClientApp::ReleaseMediaPk2()
{
    IFileManager* pMediaPk2 = m_pMediaPk2;
    if (pMediaPk2)
    {
        m_FileManager.ReleaseObject(pMediaPk2);
        if (m_FileManager.m_hDll)
            m_FileManager.FreeDll();
        m_pMediaPk2 = NULL;
    }
}

char CBSClientApp::FindModule(DWORD dwProcessID, const char* pszModule)
{
    m_Snapshot.hSnapshot = NULL;
    m_Snapshot.dwProcessID = dwProcessID;
    SetEvent(m_Snapshot.hRequest);
    WaitForSingleObject(m_Snapshot.hAck, 5000);

    HANDLE hSnapshot = m_Snapshot.hSnapshot;
    if (hSnapshot == NULL)
        return -1;
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return 0;

    MODULEENTRY32 me;
    me.dwSize = sizeof(MODULEENTRY32);
    if (!Module32First(hSnapshot, &me))
    {
        CloseHandle(m_Snapshot.hSnapshot);
        return 0;
    }

    char szDrive[_MAX_DRIVE];
    char szDir[_MAX_DIR];
    char szName[_MAX_FNAME];
    char szExt[_MAX_EXT];
    char szFile[MAX_PATH];
    do
    {
        _splitpath_s(me.szExePath, szDrive, sizeof(szDrive), szDir, sizeof(szDir), szName,
                     sizeof(szName), szExt, sizeof(szExt));
        _makepath_s(szFile, sizeof(szFile), NULL, NULL, szName, szExt);
        if (!_stricmp(pszModule, szFile))
        {
            CloseHandle(m_Snapshot.hSnapshot);
            return 1;
        }
    }
    while (Module32Next(m_Snapshot.hSnapshot, &me));

    CloseHandle(m_Snapshot.hSnapshot);
    return 0;
}

void __cdecl CBSClientApp::SnapshotThreadProc(void* pArg)
{
    SNAPSHOT_THREAD* pThread = (SNAPSHOT_THREAD*)pArg;
    WaitForSingleObject(pThread->hRequest, INFINITE);
    while (pThread->bStop != 1)
    {
        pThread->hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pThread->dwProcessID);
        SetEvent(pThread->hAck);
        WaitForSingleObject(pThread->hRequest, INFINITE);
    }
    _endthread();
}

// BUG(LD-062): the result is only the last TerminateProcess; an earlier failure is forgotten.
bool CBSClientApp::KillOtherLaunchers()
{
    m_Snapshot.hThread = (HANDLE)_beginthread(SnapshotThreadProc, 0, &m_Snapshot);
    GetTickCount();

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);
    DWORD dwSelf = GetCurrentProcessId();
    char szModule[] = "Silkroad.exe";

    bool bFirst = true;
    bool bResult = true;
    while (bFirst ? Process32First(hSnapshot, &pe) : Process32Next(hSnapshot, &pe))
    {
        bFirst = false;
        if (dwSelf == pe.th32ProcessID || pe.th32ProcessID == 0)
            continue;

        char cFound = FindModule(pe.th32ProcessID, szModule);
        if (cFound == -1)
        {
            bResult = false;
            break;
        }
        if (cFound == 1)
        {
            HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pe.th32ProcessID);
            DWORD dwExitCode = 0;
            GetExitCodeProcess(hProcess, &dwExitCode);
            bResult = TerminateProcess(hProcess, dwExitCode) == TRUE;
            CloseHandle(hProcess);
        }
    }
    CloseHandle(hSnapshot);

    if (bResult)
    {
        m_Snapshot.bStop = 1;
        SetEvent(m_Snapshot.hRequest);
        Sleep(100);
    }
    else
    {
        TerminateThread(m_Snapshot.hThread, 0);
    }
    CloseHandle(m_Snapshot.hRequest);
    CloseHandle(m_Snapshot.hAck);
    return bResult;
}

void InitLauncherDir()
{
    char szDrive[_MAX_DRIVE];
    char szDir[MAX_PATH];
    GetModuleFileNameA(NULL, g_szLauncherDir, MAX_PATH);
    _splitpath_s(g_szLauncherDir, szDrive, sizeof(szDrive), szDir, sizeof(szDir), NULL, 0, NULL,
                 0);
    _makepath_s(g_szLauncherDir, sizeof(g_szLauncherDir), szDrive, szDir, NULL, NULL);
    size_t nLength = strlen(g_szLauncherDir);
    if (g_szLauncherDir[nLength - 1] == '\\')
        g_szLauncherDir[nLength - 1] = 0;
}
