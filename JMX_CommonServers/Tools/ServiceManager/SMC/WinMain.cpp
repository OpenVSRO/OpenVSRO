// smc.exe, the service manager console of vSRO 1.188 (b34d1f3c, 2008-11-06): WinMain and the
// settings file ServiceManager.cfg.

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/security/MD5.h"
#include "ServerFramework/ServerConfig.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "FrameWindow.h"
#include "LoginDlg.h"
#include "ServerArchitecture.h"
#include "SMNet.h"

extern sSMCSetting g_SMCSetting;

// Next token of the settings text; false at the end (and every time after it).
static bool NextToken(const char** ppszText, char* pszToken)
{
    if (!*ppszText)
        return false;
    *ppszText = Cfg_ReadNextToken(*ppszText, pszToken);
    return *ppszText != NULL;
}

// 0x421CA0: ServiceManager.cfg of the current directory. The block "SMC" gives
// DivisionManager "<address>", <port> and ApplyAutoStartService <0|1>; every other block
// "<name> { <key> <value> ... }" goes to g_SMCSetting.SetValue. False without the file.
static bool LoadSetting()
{
    HANDLE hFile = CreateFileA("ServiceManager.cfg", GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;
    DWORD dwSize = GetFileSize(hFile, NULL);
    if (dwSize == INVALID_FILE_SIZE || dwSize > 1024 * 1024)
    {
        CloseHandle(hFile);
        return false;
    }
    std::vector<char> text(dwSize + 1, 0);
    DWORD read = 0;
    const BOOL loaded = ReadFile(hFile, &text[0], dwSize, &read, NULL);
    CloseHandle(hFile);
    if (!loaded || read != dwSize)
        return false;

    const char* pszPos = &text[0];
    char szToken[1024];
    while (NextToken(&pszPos, szToken))
    {
        if (!_stricmp(szToken, "SMC"))
        {
            if (!NextToken(&pszPos, szToken) || _stricmp(szToken, "{"))
                return false;
            while (NextToken(&pszPos, szToken))
            {
                if (!_stricmp(szToken, "}"))
                    break;
                if (!_stricmp(szToken, "DivisionManager"))
                {
                    if (!NextToken(&pszPos, szToken))
                        break;
                    if (!szToken[0] || strlen(szToken) >= MAX_PATH)
                        return false;
                    strcpy_s(g_SMCSetting.szDivisionManagerIP, MAX_PATH, szToken);
                    if (!NextToken(&pszPos, szToken) || strcmp(szToken, ",")
                        || !NextToken(&pszPos, szToken))
                        return false;
                    char* end = NULL;
                    const long port = strtol(szToken, &end, 10);
                    if (end == szToken || *end || port < 1 || port > 65535)
                        return false;
                    g_SMCSetting.wDivisionManagerPort = (WORD)port;
                }
                if (!_stricmp(szToken, "ApplyAutoStartService"))
                {
                    if (!NextToken(&pszPos, szToken))
                        break;
                    if (CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | SORT_STRINGSORT,
                                       szToken, lstrlenA(szToken), "1", lstrlenA("1"))
                        == CSTR_EQUAL)
                    {
                        g_SMCSetting.bApplyAutoStartService = 1;
                        g_SMCSetting.SetValue("SMC", "ApplyAutoStartService", szToken);
                    }
                    else
                    {
                        g_SMCSetting.bApplyAutoStartService = 0;
                    }
                }
            }
        }
        else
        {
            char szSection[1024];
            strcpy_s(szSection, sizeof(szSection), szToken);
            if (!NextToken(&pszPos, szToken) || _stricmp(szToken, "{"))
                return false;
            while (NextToken(&pszPos, szToken))
            {
                if (!_stricmp(szToken, "}"))
                    break;
                char szKey[1024];
                strcpy_s(szKey, sizeof(szKey), szToken);
                if (!NextToken(&pszPos, szToken))
                    break;
                g_SMCSetting.SetValue(szSection, szKey, szToken);
            }
        }
    }
    return true;
}

// 0x421920: needs the argument "1" (SMCUpdater.exe starts the console with it).
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    BSInstallSETranslator();
    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES | ICC_TAB_CLASSES
              | ICC_UPDOWN_CLASS | ICC_PROGRESS_CLASS | ICC_DATE_CLASSES | ICC_COOL_CLASSES;
    C_ASSERT((ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES | ICC_TAB_CLASSES
              | ICC_UPDOWN_CLASS | ICC_PROGRESS_CLASS | ICC_DATE_CLASSES | ICC_COOL_CLASSES)
             == 0x53F);
#ifndef OPENVSRO_SMC_INDEPENDENT
    if (!strstr(lpCmdLine, "1"))
    {
        MessageBoxA(NULL, "SMC cannot execute independently !!\n\nplease execute SMCUpdater.exe",
                    "error", MB_ICONHAND);
        return 0;
    }
#endif
    InitCommonControlsEx(&icc);
    CFrameWindow frame;

    char szModule[MAX_PATH];
    char szDrive[MAX_PATH];
    char szDir[MAX_PATH];
    char szName[MAX_PATH];
    char szExt[MAX_PATH];
    DWORD pathLength = GetModuleFileNameA(NULL, szModule, MAX_PATH);
    if (!pathLength || pathLength >= MAX_PATH
        || _splitpath_s(szModule, szDrive, MAX_PATH, szDir, MAX_PATH, szName, MAX_PATH, szExt, MAX_PATH)
        || sprintf_s(g_SMCSetting.szCurrentDir, MAX_PATH, "%s%s", szDrive, szDir) <= 0)
        return 1;
#ifdef OPENVSRO_SMC_INDEPENDENT
    // Resolve configuration and plugins relative to the installed console.
    const bool checkOnly = strcmp(lpCmdLine, "--check-config") == 0;
    const bool validConfig = SetCurrentDirectoryA(g_SMCSetting.szCurrentDir) && LoadSetting()
        && g_SMCSetting.szDivisionManagerIP[0] && g_SMCSetting.wDivisionManagerPort;
    if (checkOnly)
        return validConfig ? 0 : 1;
    if (!validConfig)
    {
        MessageBoxA(NULL, "ServiceManager.cfg is missing or has an invalid DivisionManager address or port.",
                    "Service Manager", MB_OK | MB_ICONERROR);
        return 1;
    }
#endif
    g_SMCSetting.szCurrentDir[strlen(g_SMCSetting.szCurrentDir) - 1] = 0;
#ifndef OPENVSRO_SMC_INDEPENDENT
    LoadSetting();
#endif
    g_SMCSetting.bLoggedIn = 0;

    CLoginDlg dlg(hInstance);
    const INT_PTR loginResult = dlg.DoModal();
    if (loginResult == -1)
    {
        MessageBoxA(NULL, "Cannot open the SMC login dialog.", "Service Manager", MB_OK | MB_ICONERROR);
        return 1;
    }
    if (loginResult == IDOK)
    {
        CMD5 md5;
        strcpy_s(g_SMCSetting.szUserID, MAX_PATH, dlg.m_strUserID.c_str());
        md5.Compute(dlg.m_strPassword.c_str());
        strcpy_s(g_SMCSetting.szPasswordMD5, MAX_PATH, md5.GetHexDigest());
        md5.Compute(dlg.m_strSSNumber2.c_str());
        strcpy_s(g_SMCSetting.szSSNumber2MD5, MAX_PATH, md5.GetHexDigest());

        MSG msg;
        if (frame.Create(hInstance) && GetMessageA(&msg, NULL, 0, 0))
        {
            do
            {
                // Tab moves the focus between the controls of the plugin pages.
                if (IsWindow(msg.hwnd) && msg.message == WM_KEYDOWN && msg.wParam == VK_TAB)
                {
                    HWND hFocus = GetFocus();
                    HWND hParent = GetParent(hFocus);
                    if (hFocus)
                    {
                        HWND hNext = GetNextDlgTabItem(hParent, hFocus,
                                                       GetAsyncKeyState(VK_SHIFT) < 0);
                        if (hNext)
                            SetFocus(hNext);
                    }
                }
                else
                {
                    TranslateMessage(&msg);
                    DispatchMessageA(&msg);
                }
            } while (GetMessageA(&msg, NULL, 0, 0));
        }
        frame.ClearPlugins();
        g_ServerArchitecture.Clear();
        g_SMNet.Shutdown();
    }
    return 0;
}
