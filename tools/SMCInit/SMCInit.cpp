// SMCInit.cpp: a standalone helper for the SMC (ServiceManager console).
//
// It covers the two setup gaps the SMC plugins log at start-up:
//
// 1. SR_UserEdit needs the seeded client registry value
//    HKLM\SOFTWARE\Joymax\Silkroad\InstallPath to find
//    <InstallPath>\Setting\gmwpfort.dat (the GM waypoint file). Without it
//    the plugin logs "SR_UserEdit : SilkRoad Client is not Installed".
//    On start-up, when the value is missing, this tool asks for the client
//    folder with a folder picker; the main dialog can change it any time.
//
// 2. The ServerControl plugin loads <SMC folder>\SMC_ServerControl.cfg (the
//    architecture view layout, version 2) and logs "ServerControl.cfg is old"
//    when the file is missing data or its figure count does not match the
//    figures built from the loaded architecture (1 division + the shards +
//    machine figures of 7 machines, ARCH_MACHINES_PER_FIGURE in the plugin).
//    The figure count therefore has to be told here; the rectangles and flags
//    are the plugin's own creation defaults, so a matching file loads without
//    the warning. (A mismatching file is ignored by the plugin and rewritten
//    by it on exit.)
//
// The manifest asks for the administrator role (requireAdministrator), so
// every launch already runs elevated and the HKLM write cannot be denied.
// The --elevated relaunch below stays as a fallback for a stripped manifest.
//
// Command line (no window when complete):
//   SMCInit --auto [--elevated] --client <folder> --smc <folder>
//            [--shards N] [--machines N] [--noregistry] [--nocfg]

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdio.h>
#include <string.h>

#include "resource.h"

namespace
{

const char* const kSilkroadKey = "SOFTWARE\\Joymax\\Silkroad";
const char* const kInstallPathValue = "InstallPath";
const int kLayoutVersion = 2;          // ARCH_LAYOUT_VERSION of the plugin
const int kMachinesPerFigure = 7;      // ARCH_MACHINES_PER_FIGURE of the plugin

struct Options
{
    char szClientPath[MAX_PATH];
    char szSmcPath[MAX_PATH];
    int nShards;
    int nMachines;
    BOOL bRegistry;
    BOOL bCfg;
    BOOL bAuto;
    BOOL bElevated;

    Options()
        : nShards(1)
        , nMachines(1)
        , bRegistry(TRUE)
        , bCfg(TRUE)
        , bAuto(FALSE)
        , bElevated(FALSE)
    {
        szClientPath[0] = '\0';
        szSmcPath[0] = '\0';
    }
};

void GetExeDir(char* pszDir, DWORD cchDir)
{
    GetModuleFileNameA(NULL, pszDir, cchDir);
    char* pszSlash = strrchr(pszDir, '\\');
    if (pszSlash != NULL)
        *pszSlash = '\0';
    else
        pszDir[0] = '\0';
}

bool ReadInstallPath(char* pszPath, DWORD cchPath)
{
    HKEY hkey = NULL;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, kSilkroadKey, 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS)
        return false;
    DWORD dwType = 0;
    DWORD cb = cchPath;
    LONG result = RegQueryValueExA(hkey, kInstallPathValue, NULL, &dwType,
                                   (LPBYTE)pszPath, &cb);
    RegCloseKey(hkey);
    return result == ERROR_SUCCESS && cb > 0;
}

void StripTrailingSlash(char* pszPath)
{
    size_t nLen = strlen(pszPath);
    while (nLen > 3 && pszPath[nLen - 1] == '\\')
        pszPath[--nLen] = '\0';
}

bool BrowseForFolder(HWND hwndParent, const char* pszTitle, const char* pszInitial,
                     char* pszFolder, DWORD cchFolder)
{
    BROWSEINFOA browse;
    memset(&browse, 0, sizeof(browse));
    browse.hwndOwner = hwndParent;
    browse.lpszTitle = pszTitle;
    browse.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    browse.lpfn = NULL;
    browse.lParam = (LPARAM)pszInitial;
    // SHBrowseForFolder has no initial-directory parameter in this SDK range:
    // seed it through the callback.
    struct Seed
    {
        static int CALLBACK BrowseCallback(HWND hwnd, UINT uMsg, LPARAM lParam, LPARAM lpData)
        {
            if (uMsg == BFFM_INITIALIZED && lpData != 0)
                SendMessageA(hwnd, BFFM_SETSELECTIONA, TRUE, lpData);
            return 0;
        }
    };
    browse.lpfn = Seed::BrowseCallback;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&browse);
    if (pidl == NULL)
        return false;
    bool bOk = SHGetPathFromIDListA(pidl, pszFolder) != FALSE;
    CoTaskMemFree(pidl);
    return bOk;
}

bool WriteInstallPath(const char* pszPath)
{
    HKEY hkey = NULL;
    LONG result = RegCreateKeyExA(HKEY_LOCAL_MACHINE, kSilkroadKey, 0, NULL, 0,
                                  KEY_WRITE, NULL, &hkey, NULL);
    if (result != ERROR_SUCCESS)
        return false;
    result = RegSetValueExA(hkey, kInstallPathValue, 0, REG_SZ,
                            (const BYTE*)pszPath, (DWORD)(strlen(pszPath) + 1));
    RegCloseKey(hkey);
    return result == ERROR_SUCCESS;
}

bool WriteLayoutCfg(const char* pszSmcDir, int nShards, int nMachines)
{
    int nMachineFigures = nMachines > 0 ? (nMachines + kMachinesPerFigure - 1) / kMachinesPerFigure : 0;
    int nCount = 1 + nShards + nMachineFigures;

    struct FigureLayout
    {
        int bExpanded;
        RECT rc;
        int bVisible;
        int bAlarmEnabled;
    };

    char szPath[MAX_PATH];
    _snprintf_s(szPath, sizeof(szPath), _TRUNCATE, "%s\\SMC_ServerControl.cfg", pszSmcDir);

    // The plugin creates: the division figure, one per shard (190 apart), then
    // the machine figures (240 apart). Alarm defaults to disabled (the plugin
    // leaves the flag unset on fresh figures).
    int x = 200;
    FigureLayout* aFigures = new FigureLayout[nCount];
    int nIndex = 0;
    aFigures[nIndex].bExpanded = FALSE;
    aFigures[nIndex].rc.left = 10;
    aFigures[nIndex].rc.top = 10;
    aFigures[nIndex].rc.right = 190;
    aFigures[nIndex].rc.bottom = 70;
    aFigures[nIndex].bVisible = TRUE;
    aFigures[nIndex].bAlarmEnabled = FALSE;
    ++nIndex;
    for (int i = 0; i < nShards; ++i)
    {
        aFigures[nIndex].bExpanded = FALSE;
        aFigures[nIndex].rc.left = x;
        aFigures[nIndex].rc.top = 10;
        aFigures[nIndex].rc.right = x + 180;
        aFigures[nIndex].rc.bottom = 90;
        aFigures[nIndex].bVisible = TRUE;
        aFigures[nIndex].bAlarmEnabled = FALSE;
        ++nIndex;
        x += 190;
    }
    for (int i = 0; i < nMachineFigures; ++i)
    {
        aFigures[nIndex].bExpanded = FALSE;
        aFigures[nIndex].rc.left = x;
        aFigures[nIndex].rc.top = 10;
        aFigures[nIndex].rc.right = x + 230;
        aFigures[nIndex].rc.bottom = 90;
        aFigures[nIndex].bVisible = TRUE;
        aFigures[nIndex].bAlarmEnabled = FALSE;
        ++nIndex;
        x += 240;
    }

    // Keep the previous file as *.bak before replacing it.
    DWORD dwAttr = GetFileAttributesA(szPath);
    if (dwAttr != INVALID_FILE_ATTRIBUTES)
    {
        char szBak[MAX_PATH];
        _snprintf_s(szBak, sizeof(szBak), _TRUNCATE, "%s.bak", szPath);
        CopyFileA(szPath, szBak, FALSE);
    }

    FILE* fp = NULL;
    if (fopen_s(&fp, szPath, "wb") != 0)
    {
        delete[] aFigures;
        return false;
    }
    int nVersion = kLayoutVersion;
    fwrite(&nVersion, 4, 1, fp);
    fwrite(&nCount, 4, 1, fp);
    for (int i = 0; i < nCount; ++i)
    {
        fwrite(&aFigures[i].bExpanded, 4, 1, fp);
        fwrite(&aFigures[i].rc, sizeof(RECT), 1, fp);
        fwrite(&aFigures[i].bVisible, 4, 1, fp);
        fwrite(&aFigures[i].bAlarmEnabled, 4, 1, fp);
    }
    POINT ptScroll;
    ptScroll.x = 0;
    ptScroll.y = 0;
    fwrite(&ptScroll, sizeof(POINT), 1, fp);
    fclose(fp);

    delete[] aFigures;
    return true;
}

void QuoteArg(char* pszOut, size_t cchOut, const char* pszArg)
{
    _snprintf_s(pszOut, cchOut, _TRUNCATE, "\"%s\"", pszArg);
}

bool RelaunchElevated(const Options& options)
{
    char szExe[MAX_PATH];
    GetModuleFileNameA(NULL, szExe, sizeof(szExe));

    char szClient[MAX_PATH];
    char szSmc[MAX_PATH];
    QuoteArg(szClient, sizeof(szClient), options.szClientPath);
    QuoteArg(szSmc, sizeof(szSmc), options.szSmcPath);

    char szParams[1024];
    _snprintf_s(szParams, sizeof(szParams), _TRUNCATE,
                "--auto --elevated --client %s --smc %s --shards %d --machines %d %s %s",
                szClient, szSmc, options.nShards, options.nMachines,
                options.bRegistry ? "" : "--noregistry",
                options.bCfg ? "" : "--nocfg");

    SHELLEXECUTEINFOA sei;
    memset(&sei, 0, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = "runas";
    sei.lpFile = szExe;
    sei.lpParameters = szParams;
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExA(&sei))
        return false;
    if (sei.hProcess != NULL)
    {
        WaitForSingleObject(sei.hProcess, INFINITE);
        CloseHandle(sei.hProcess);
    }
    return true;
}

void GetDlgTextSafe(HWND hwndDlg, UINT nID, char* pszText, DWORD cchText)
{
    GetDlgItemTextA(hwndDlg, nID, pszText, cchText);
}

int GetDlgIntSafe(HWND hwndDlg, UINT nID, int nDefault)
{
    BOOL bTranslated = FALSE;
    int nValue = GetDlgItemInt(hwndDlg, nID, &bTranslated, FALSE);
    return bTranslated ? nValue : nDefault;
}

// Runs the writes selected in options. On ACCESS_DENIED at the registry and
// not yet elevated, relaunches elevated and returns true. Shows the summary
// unless options.bAuto (then the caller uses the return code only).
bool ApplyOptions(const Options& options, HWND hwndParent)
{
    char szSummary[1024];
    szSummary[0] = '\0';

    if (options.bRegistry)
    {
        if (!WriteInstallPath(options.szClientPath))
        {
            if (GetLastError() == ERROR_ACCESS_DENIED && !options.bElevated)
            {
                if (RelaunchElevated(options))
                    return true;
            }
            if (!options.bAuto)
                MessageBoxA(hwndParent,
                            "Failed to write HKLM\\SOFTWARE\\Joymax\\Silkroad\\InstallPath.\r\n"
                            "Run this tool as administrator.",
                            "SMC Init", MB_OK | MB_ICONERROR);
            return false;
        }
        _snprintf_s(szSummary + strlen(szSummary), sizeof(szSummary) - strlen(szSummary),
                    _TRUNCATE, "Registry InstallPath = %s\r\n", options.szClientPath);
    }

    if (options.bCfg)
    {
        if (!WriteLayoutCfg(options.szSmcPath, options.nShards, options.nMachines))
        {
            if (!options.bAuto)
                MessageBoxA(hwndParent, "Failed to create SMC_ServerControl.cfg.",
                            "SMC Init", MB_OK | MB_ICONERROR);
            return false;
        }
        int nMachineFigures = options.nMachines > 0
                                  ? (options.nMachines + kMachinesPerFigure - 1) / kMachinesPerFigure
                                  : 0;
        _snprintf_s(szSummary + strlen(szSummary), sizeof(szSummary) - strlen(szSummary),
                    _TRUNCATE, "SMC_ServerControl.cfg: %d figures (1 division + %d shards + %d machine)\r\n",
                    1 + options.nShards + nMachineFigures, options.nShards, nMachineFigures);
    }

    if (!options.bAuto && szSummary[0] != '\0')
        MessageBoxA(hwndParent, szSummary, "SMC Init", MB_OK | MB_ICONINFORMATION);
    return true;
}

INT_PTR CALLBACK MainDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_INITDIALOG:
    {
        char szDir[MAX_PATH];
        Options* pOptions = (Options*)lParam;
        SetWindowLongA(hwndDlg, GWL_USERDATA, (LONG)pOptions);

        SetDlgItemTextA(hwndDlg, IDC_CLIENT_PATH, pOptions->szClientPath);
        if (pOptions->szSmcPath[0] == '\0')
            GetExeDir(pOptions->szSmcPath, sizeof(pOptions->szSmcPath));
        SetDlgItemTextA(hwndDlg, IDC_SMC_PATH, pOptions->szSmcPath);
        SetDlgItemInt(hwndDlg, IDC_SHARDS, (UINT)pOptions->nShards, FALSE);
        SetDlgItemInt(hwndDlg, IDC_MACHINES, (UINT)pOptions->nMachines, FALSE);
        CheckDlgButton(hwndDlg, IDC_CHK_REGISTRY, pOptions->bRegistry ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(hwndDlg, IDC_CHK_CFG, pOptions->bCfg ? BST_CHECKED : BST_UNCHECKED);
        (void)szDir;
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_BROWSE_CLIENT:
        {
            char szFolder[MAX_PATH];
            char szInitial[MAX_PATH];
            GetDlgTextSafe(hwndDlg, IDC_CLIENT_PATH, szInitial, sizeof(szInitial));
            if (BrowseForFolder(hwndDlg, "Select the Silkroad client folder",
                                szInitial, szFolder, sizeof(szFolder)))
                SetDlgItemTextA(hwndDlg, IDC_CLIENT_PATH, szFolder);
            return TRUE;
        }
        case IDC_BROWSE_SMC:
        {
            char szFolder[MAX_PATH];
            char szInitial[MAX_PATH];
            GetDlgTextSafe(hwndDlg, IDC_SMC_PATH, szInitial, sizeof(szInitial));
            if (BrowseForFolder(hwndDlg, "Select the SMC folder (smc.exe)",
                                szInitial, szFolder, sizeof(szFolder)))
                SetDlgItemTextA(hwndDlg, IDC_SMC_PATH, szFolder);
            return TRUE;
        }
        case IDC_APPLY:
        {
            Options options;
            Options* pSaved = (Options*)GetWindowLongA(hwndDlg, GWL_USERDATA);
            if (pSaved != NULL)
                options.bElevated = pSaved->bElevated;

            GetDlgTextSafe(hwndDlg, IDC_CLIENT_PATH, options.szClientPath,
                           sizeof(options.szClientPath));
            GetDlgTextSafe(hwndDlg, IDC_SMC_PATH, options.szSmcPath,
                           sizeof(options.szSmcPath));
            options.nShards = GetDlgIntSafe(hwndDlg, IDC_SHARDS, 1);
            options.nMachines = GetDlgIntSafe(hwndDlg, IDC_MACHINES, 1);
            options.bRegistry = IsDlgButtonChecked(hwndDlg, IDC_CHK_REGISTRY) == BST_CHECKED;
            options.bCfg = IsDlgButtonChecked(hwndDlg, IDC_CHK_CFG) == BST_CHECKED;

            StripTrailingSlash(options.szClientPath);
            StripTrailingSlash(options.szSmcPath);

            if (options.bRegistry)
            {
                char szClientExe[MAX_PATH];
                _snprintf_s(szClientExe, sizeof(szClientExe), _TRUNCATE,
                            "%s\\sro_client.exe", options.szClientPath);
                if (GetFileAttributesA(szClientExe) == INVALID_FILE_ATTRIBUTES)
                {
                    if (MessageBoxA(hwndDlg,
                                    "This folder does not contain sro_client.exe.\r\n"
                                    "Write the InstallPath anyway?",
                                    "SMC Init", MB_YESNO | MB_ICONEXCLAMATION) != IDYES)
                        return TRUE;
                }
            }

            if (ApplyOptions(options, hwndDlg))
                EndDialog(hwndDlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(hwndDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void ParseArgs(int argc, char* argv[], Options& options)
{
    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--auto") == 0)
            options.bAuto = TRUE;
        else if (strcmp(argv[i], "--elevated") == 0)
            options.bElevated = TRUE;
        else if (strcmp(argv[i], "--noregistry") == 0)
            options.bRegistry = FALSE;
        else if (strcmp(argv[i], "--nocfg") == 0)
            options.bCfg = FALSE;
        else if (strcmp(argv[i], "--client") == 0 && i + 1 < argc)
            lstrcpynA(options.szClientPath, argv[++i], sizeof(options.szClientPath));
        else if (strcmp(argv[i], "--smc") == 0 && i + 1 < argc)
            lstrcpynA(options.szSmcPath, argv[++i], sizeof(options.szSmcPath));
        else if (strcmp(argv[i], "--shards") == 0 && i + 1 < argc)
            options.nShards = atoi(argv[++i]);
        else if (strcmp(argv[i], "--machines") == 0 && i + 1 < argc)
            options.nMachines = atoi(argv[++i]);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    OleInitialize(NULL);

    Options options;
    ParseArgs(__argc, __argv, options);

    if (options.bAuto)
    {
        if (options.szSmcPath[0] == '\0')
            GetExeDir(options.szSmcPath, sizeof(options.szSmcPath));
        StripTrailingSlash(options.szClientPath);
        StripTrailingSlash(options.szSmcPath);
        bool bOk = ApplyOptions(options, NULL);
        OleUninitialize();
        return bOk ? 0 : 1;
    }

    // Ask for the client folder right away when InstallPath is not seeded yet;
    // otherwise prefill the dialog with the stored value.
    if (!ReadInstallPath(options.szClientPath, sizeof(options.szClientPath)))
    {
        char szFolder[MAX_PATH];
        szFolder[0] = '\0';
        if (BrowseForFolder(NULL,
                            "Silkroad client is not registered yet.\r\n"
                            "Select the Silkroad client folder (InstallPath):",
                            szFolder[0] != '\0' ? szFolder : NULL,
                            szFolder, sizeof(szFolder)))
            lstrcpynA(options.szClientPath, szFolder, sizeof(options.szClientPath));
    }

    INT_PTR nResult = DialogBoxParamA(hInstance, MAKEINTRESOURCEA(IDD_MAIN), NULL,
                                      MainDlgProc, (LPARAM)&options);
    OleUninitialize();
    return nResult == IDOK ? 0 : 1;
}
