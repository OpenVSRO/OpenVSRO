#include "BSNet/SessionEvent.h"
#include "ModulePatchWindow.h"
#include "project/win32_ui_compat.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "ThirdParty/zlib-1.1.4/zlib.h"

#include <algorithm>
#include <list>
#include <stdio.h>

using namespace ServerFramework;

namespace
{
    enum
    {
        ModuleTree = 100, FileGroups = 102, FileDirectories = 103,
        ReadPatch = 4102, ClearUnknown = 4103, AnalyzePatch = 4104, StartUpload = 4105,
        RequestVersions = 0x7003, RequestPrepare = 0x7104, UploadManifest = 0x7100,
        ReceivedVersions = 0xB003, ReceivedPrepare = 0xB104, ReceivedUpload = 0xB100,
        Progress = 0x3101, Result = 0x3102, RequestFile = 0x6004, FileResponse = 0xA004,
        FileStarted = 0x1004, FileCompleted = 0x1005, FileFailed = 0x1006
    };

    const char WindowName[] = "CModulePatchWindow";
    const UINT PrepareTimer = 0x7351;

    std::string PatchDirectory(const char* configured)
    {
        char path[MAX_PATH], full[MAX_PATH];
        if (configured[0] == '\\' || (strlen(configured)>1 && configured[1]==':'))
            strcpy_s(path,configured);
        else {
            GetModuleFileNameA(NULL,path,MAX_PATH);
            char* slash=strrchr(path,'\\'); if(slash)slash[1]=0;
            strcat_s(path,configured);
        }
        DWORD length=GetFullPathNameA(path,MAX_PATH,full,NULL);
        return length && length<MAX_PATH ? full : "";
    }

    const char* ReadSetting(const sSMCSetting* settings, const char* key, const char* fallback)
    {
        const SMCSettingSectionMap::const_iterator section = settings->mapSection.find("ModulePatch");
        if (section == settings->mapSection.end())
            return fallback;
        const SMCSettingValueMap::const_iterator value = section->second->find(key);
        return value == section->second->end() ? fallback : value->second.c_str();
    }

    void MakeControl(CWin32Control_Base& control, HWND parent, HINSTANCE module,
                     HFONT font, LPCSTR type, LPCSTR text,
                     DWORD exStyle, int id, int x, int y, int width, int height)
    {
        RECT bounds = { x, y, x + width, y + height };
        if (control.CreateWin32Window(exStyle, type, text, WS_CHILD | WS_VISIBLE,
                                      parent, module, bounds, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id))))
            control.SetFont(font);
    }

    std::string FileRelativePath(const MODULE_VERSION_FILE& file)
    {
        if (file.szPath[0] == '\0' || strcmp(file.szPath, ".") == 0)
            return file.szName;
        const char* path = file.szPath;
        if (path[0] == '\\')
            path += path[1] == '\\' ? 2 : 1;
        return *path ? std::string(path) + '\\' + file.szName : file.szName;
    }

    // 0x100050F0 / 0x10005190: create the parents of the temporary file.
    bool EnsureDirectory(const std::string& path)
    {
        const DWORD attributes = GetFileAttributesA(path.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES)
            return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        const size_t split = path.find_last_of("\\/");
        if (split != std::string::npos && !EnsureDirectory(path.substr(0, split)))
            return false;
        return CreateDirectoryA(path.c_str(), NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
    }

    // 0x10004F70: DWORD original size followed by the zlib stream.
    bool CompressPatchFile(const std::string& source, const std::string& target, DWORD& packedSize)
    {
        const HANDLE input = CreateFileA(source.c_str(), GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                         FILE_ATTRIBUTE_NORMAL, NULL);
        if (input == INVALID_HANDLE_VALUE)
            return false;
        LARGE_INTEGER size;
        if (!GetFileSizeEx(input, &size) || size.HighPart != 0 ||
            size.QuadPart + size.QuadPart / 10 + 64 + sizeof(DWORD) > MAXDWORD)
        {
            CloseHandle(input);
            return false;
        }
        std::vector<BYTE> clear(size.LowPart ? size.LowPart : 1);
        DWORD transferred = 0;
        const BOOL loaded = ReadFile(input, &clear[0], size.LowPart, &transferred, NULL);
        CloseHandle(input);
        if (!loaded || transferred != size.LowPart)
            return false;

        uLongf length = size.LowPart + size.LowPart / 10 + 64;
        std::vector<BYTE> compressed(sizeof(DWORD) + length);
        memcpy(&compressed[0], &size.LowPart, sizeof(DWORD));
        if (compress(&compressed[sizeof(DWORD)], &length, &clear[0], size.LowPart) != Z_OK)
            return false;
        if (!EnsureDirectory(target.substr(0, target.find_last_of('\\'))))
            return false;
        const HANDLE output = CreateFileA(target.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                          FILE_ATTRIBUTE_NORMAL, NULL);
        if (output == INVALID_HANDLE_VALUE)
            return false;
        packedSize = static_cast<DWORD>(sizeof(DWORD) + length);
        const BOOL saved = WriteFile(output, &compressed[0], packedSize, &transferred, NULL);
        CloseHandle(output);
        return saved && transferred == packedSize;
    }

    bool IsSingleContentModule(const char* name)
    {
        const char* names[] = { "Certification", "GlobalManager", "GatewayServer", "DownloadServer",
                                "FarmManager", "AgentServer", "MachineManager", "SMC" };
        for (int index = 0; index < _countof(names); ++index)
            if (_stricmp(name, names[index]) == 0)
                return true;
        return false;
    }
}

// 0x10001640, deleting destructor 0x100017F0.
CWin32Control_Static::~CWin32Control_Static()
{
}

// 0x10001250
CModulePatchWindow::CModulePatchWindow()
    : m_net(NULL), m_arch(NULL), m_instance(NULL), m_font(NULL),
      m_moduleID(0), m_contentID(0), m_pack(true), m_activeFileSession(0),
      m_preparing(false), m_prepared(false), m_prepareTick(0)
{
}

// 0x10001A20, deleting destructor 0x10001520
CModulePatchWindow::~CModulePatchWindow()
{
    if (m_font)
        DeleteObject(m_font);
}

// 0x10001CC0
bool CModulePatchWindow::Create(const sPluginCreateInfo& info)
{
    if (!m_checker.Load())
    {
        SMLog(SM_LOG_FATAL, "cannot load ^4verdata.dll");
        SMLog(SM_LOG_FATAL, "cannot initialize version checker");
        return false;
    }
    m_net = info.pNet;
    m_arch = info.pArch;
    m_instance = info.hPlugin;
    m_source = PatchDirectory(ReadSetting(info.pSetting, "SrcPath", ".\\Patch_Internal"));
    m_destination = PatchDirectory(ReadSetting(info.pSetting, "DestPath", ".\\Patch_Internal_Comp"));

    RECT initial = {0, 0, 10, 10};
    if (!SMC_RegisterWindowClass(m_instance, NULL, WindowName, GetSysColorBrush(COLOR_BTNFACE)) ||
        !CreateWin32Window(WS_EX_CLIENTEDGE, WindowName, WindowName, WS_CHILD | WS_VISIBLE,
                           info.hParent, m_instance, initial, NULL))
        return false;
    if (!m_modules.Create(m_instance, m_hWnd) || !m_files.Create(m_instance, m_hWnd) ||
        !m_groups.Create(m_instance, m_hWnd) || !m_directories.Create(m_instance, m_hWnd))
        return false;

    InsertMsgHandler(WM_PAINT, &CModulePatchWindow::OnPaint);
    InsertMsgHandler(WM_SIZE, &CModulePatchWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CModulePatchWindow::OnNotify);
    InsertMsgHandler(WM_TIMER, &CModulePatchWindow::OnPrepareTimer);
    InsertCommandHandler(ReadPatch, &CModulePatchWindow::OnReadPatchData);
    InsertCommandHandler(ClearUnknown, &CModulePatchWindow::OnClearUnknown);
    InsertCommandHandler(AnalyzePatch, &CModulePatchWindow::OnAnalyze);
    InsertCommandHandler(StartUpload, &CModulePatchWindow::OnStartUpload);

    m_font = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    const char* fields[] = { "ModuleName", "ContentID", "Latest Version", "Patch Version" };
    const RECT labels[] = {
        {205, 7, 285, 27}, {205, 27, 285, 47}, {400, 7, 500, 27}, {400, 27, 500, 47}
    };
    const RECT values[] = {
        {290, 5, 390, 25}, {290, 25, 390, 45}, {505, 5, 565, 25}, {505, 25, 565, 45}
    };
    for (int index = 0; index < _countof(fields); ++index)
    {
        const RECT& label = labels[index];
        const RECT& value = values[index];
        MakeControl(m_fieldLabels[index], m_hWnd, m_instance, m_font, "STATIC", fields[index],
                                           0, 0, label.left, label.top, label.right - label.left, 20);
        MakeControl(m_valueFields[index], m_hWnd, m_instance, m_font, "STATIC", "",
                                           WS_EX_STATICEDGE, 4096 + index,
                                           value.left, value.top, value.right - value.left, 20);
    }
    MakeControl(m_valueFields[4], m_hWnd, m_instance, m_font, "STATIC", "",
                                  WS_EX_STATICEDGE, 4100, 568, 5, 100, 20);
    MakeControl(m_description, m_hWnd, m_instance, m_font, "EDIT", "",
                                WS_EX_STATICEDGE, 4101, 568, 25, 100, 20);
    const char* actions[] = { "Read patch files", "Remove unknown", "Analyze changes", "Upload patch" };
    for (int index = 0; index < _countof(actions); ++index)
        MakeControl(m_buttons[index], m_hWnd, m_instance, m_font, "BUTTON", actions[index],
                                       WS_EX_STATICEDGE, ReadPatch + index, 205 + index * 180, 50, 130, 20);
    for (int index = 0; index < _countof(m_arrows); ++index)
        MakeControl(m_arrows[index], m_hWnd, m_instance, m_font, "STATIC", "======>",
                                      0, 0, 336 + index * 180, 52, 49, 20);

    SetButtons(false, false, false, false);
    RefreshModules();
    OnSize(0, 0);
    SMLog(SM_LOG_NOTIFY, "SrcPath : ^2%s", m_source.c_str());
    SMLog(SM_LOG_NOTIFY, "DestPath : ^2%s", m_destination.c_str());
    m_fileTransfer.m_pEngine = g_pBSNet;
    m_fileTransfer.m_dwFlags = FILETRANS_FLAG_SEND;
    return true;
}

// 0x10002430
void CModulePatchWindow::Destroy()
{
    KillTimer(m_hWnd,PrepareTimer);
    m_preparing=false; m_prepared=false;
    m_versions.clear();
    m_originalFiles.clear();
    m_localFiles.clear();
    m_transfers.clear();
    m_activeFileSession = 0;
    m_fileTransfer.Reset();
    m_checker.Release();
}

// 0x10002690
LRESULT CModulePatchWindow::OnPaint(WPARAM, LPARAM)
{
    PAINTSTRUCT paint;
    const HDC dc = BeginPaint(m_hWnd, &paint);
    RECT client;
    GetClientRect(&client);
    int available=client.right-220;
    if(available<320)available=320;
    int buttonWidth=(available-30)/4;
    for(int i=0;i<4;++i)MoveWindow(m_buttons[i].GetHWnd(),205+i*(buttonWidth+10),52,buttonWidth,28,TRUE);
    for(int i=0;i<3;++i)ShowWindow(m_arrows[i].GetHWnd(),SW_HIDE);
    MoveWindow(m_description.GetHWnd(),568,25,client.right>580?client.right-580:100,22,TRUE);
    const COLORREF color = GetSysColor(COLOR_BTNFACE);
    Gdi_DrawRectFillOutline(dc, &client, color, color);
    EndPaint(m_hWnd, &paint);
    return 0;
}

// 0x10002720
LRESULT CModulePatchWindow::OnSize(WPARAM, LPARAM)
{
    RECT client;
    GetClientRect(&client);
    MoveWindow(m_modules.GetHWnd(), 0, 0, 200, client.bottom, TRUE);
    MoveWindow(m_groups.GetHWnd(), 205, 92, 286, 150, TRUE);
    MoveWindow(m_directories.GetHWnd(), 205, 250, 286, client.bottom>250?client.bottom-250:1, TRUE);
    MoveWindow(m_files.GetHWnd(), 505, 92, client.right>505?client.right-505:1, client.bottom>92?client.bottom-92:1, TRUE);
    Update();
    return 0;
}

void CModulePatchWindow::RefreshModules()
{
    m_modules.Clear();
    const CertModuleList& modules = *m_arch->GetModuleList();
    for (CertModuleList::const_iterator it = modules.begin(); it != modules.end(); ++it)
        if (_stricmp((*it)->szName, "ServiceManager") != 0)
            m_modules.AddModule((*it)->byID, (*it)->szName);
    m_net->SendMsg(m_net->AllocMsg(RequestVersions));
}

// 0x10002830
void CModulePatchWindow::ReadVersions(CMassiveMsg& msg)
{
    BYTE result;
    msg >> result;
    if (result == 2)
    {
        SMLog(SM_LOG_FATAL, "cannot retrieve module version data");
        return;
    }
    for (msg >> result; result; msg >> result)
    {
        MODULE_VERSION version;
        msg >> version;
        if (!m_arch->FindModuleByID(version.byModuleID))
        {
            SMLog(SM_LOG_WARNING, "invalid module version : ^3%d, ^4%.*s",
                  version.byModuleID, sizeof(version.szVersion), version.szVersion);
            continue;
        }
        m_versions.push_back(version);
        char label[MAX_PATH];
        sprintf_s(label, "%.*s [%lu]", sizeof(version.szVersion), version.szVersion, version.dwVersion);
        m_modules.AddVersion(version.byModuleID, label);
    }
    Update();
}

// 0x10003910
const MODULE_VERSION* CModulePatchWindow::LatestVersion(BYTE module, BYTE content) const
{
    const MODULE_VERSION* latest = NULL;
    for (Versions::const_iterator it = m_versions.begin(); it != m_versions.end(); ++it)
        if (it->byModuleID == module && (!content || it->ab0[5] == content) &&
            (!latest || it->dwVersion > latest->dwVersion))
            latest = &*it;
    return latest;
}

// 0x100029C0
LRESULT CModulePatchWindow::OnNotify(WPARAM control, LPARAM notification)
{
    const NMHDR& event = *reinterpret_cast<const NMHDR*>(notification);
    if (control == FileGroups && event.code == NM_DBLCLK)
    {
        DWORD group;
        if (m_groups.SelectedGroup(group))
            PopulateFiles(group, NULL);
    }
    else if (control == FileDirectories && event.code == NM_CLICK)
    {
        std::string path;
        if (m_directories.GetPathAtCursor(path))
            PopulateFiles(255, path.c_str());
    }
    else if (control == ModuleTree && event.code == NM_RCLICK)
    {
        BYTE id;
        if (!m_modules.GetModuleAtCursor(id))
            return 0;
        const CERT_MODULE* module = m_arch->FindModuleByID(id);
        if (!module)
            return 0;
        const bool single = IsSingleContentModule(module->szName);
        std::vector<BYTE> contents;
        const HMENU menu = CreatePopupMenu();
        if (!menu)
            return 0;
        if (single)
        {
            const MODULE_VERSION* version = LatestVersion(id, 0);
            contents.push_back(version ? version->ab0[5] : 0);
            AppendMenuA(menu, MF_STRING, 256, "Patch");
        }
        else
        {
            const CertFarmContentList& links = *m_arch->GetFarmContentList();
            for (CertFarmContentList::const_iterator it = links.begin(); it != links.end(); ++it)
            {
                char label[MAX_PATH];
                const BYTE content = (*it)->byContentID;
                sprintf_s(label, "Patch : %s %d", module->szName, content);
                AppendMenuA(menu, MF_STRING, 256 + contents.size(), label);
                contents.push_back(content);
            }
        }
        POINT point;
        GetCursorPos(&point);
        const UINT command = TrackPopupMenu(menu, TPM_RETURNCMD, point.x, point.y, 0, event.hwndFrom, NULL);
        DestroyMenu(menu);
        if (command >= 256 && command - 256 < contents.size())
            Prepare(id, contents[command - 256], !single);
    }
    return 0;
}

// 0x10002FC0
void CModulePatchWindow::Prepare(BYTE module, BYTE content, bool pack)
{
    if (!content || m_preparing || m_activeFileSession)
        return;
    const CERT_MODULE* selected=m_arch->FindModuleByID(module);
    if (!selected || !m_net->IsConnected()) {
        SMLog(SM_LOG_FATAL,"Cannot prepare patch: select a valid module and connect to GlobalManager.");
        return;
    }
    const CERT_MODULE* download = m_arch->FindModuleByName("DownloadServer");
    const ServerBodyList& bodies = *m_arch->GetServerBodyList();
    for (ServerBodyList::const_iterator it = bodies.begin(); it != bodies.end(); ++it)
        if (download && (*it)->pModule == download && ((*it)->nState == 0 || (*it)->nState == 8))
        {
            SMLog(SM_LOG_FATAL, "cannot prepare patch : ^3%d:^4%s is offline", (*it)->wID, download->szName);
            return;
        }
    m_moduleID = module;
    m_contentID = content;
    m_pack = pack;
    m_prepared=false;
    SMLog(SM_LOG_NOTIFY, "start prepare patch : name : ^4%s ^0content id : ^4%d",
          m_arch->FindModuleByID(module)->szName, content);
    CMsg* msg = m_net->AllocMsg(RequestPrepare);
    *msg << module << content;
    m_preparing=m_net->SendMsg(msg);
    m_prepareTick=GetTickCount();
    if (!m_preparing) { SetButtons(true,false,false,false); return; }
    SetTimer(m_hWnd,PrepareTimer,1000,NULL);
    SetButtons(false, false, false, false);
}

LRESULT CModulePatchWindow::OnPrepareTimer(WPARAM id, LPARAM)
{
    if (id==PrepareTimer && m_preparing &&
        (!m_net->IsConnected() || GetTickCount()-m_prepareTick>30000)) {
        KillTimer(m_hWnd,PrepareTimer);m_preparing=false;
        SetButtons(true,false,false,false);
        SMLog(SM_LOG_FATAL,"Patch preparation timed out or disconnected. Reconnect and retry Read Patch Data.");
    }
    return 0;
}

// 0x100031C0
void CModulePatchWindow::ReadPreparedPatch(CMassiveMsg& msg)
{
    m_preparing=false; KillTimer(m_hWnd,PrepareTimer);
    BYTE result;
    msg >> result;
    if (result == 2)
    {
        msg >> result;
        const char* errors[] = { "", "another user patch in progress", "front server prepare patch fail", "DB error" };
        if (result > 0 && result < _countof(errors))
            SMLog(SM_LOG_FATAL, "cannot prepare patch : ^4%s", errors[result]);
        m_prepared=false; SetButtons(true,false,false,false);
        return;
    }
    for (Versions::iterator it = m_versions.begin(); it != m_versions.end(); )
        if (it->byModuleID == m_moduleID)
            it = m_versions.erase(it);
        else
            ++it;
    for (msg >> result; result; msg >> result)
    {
        MODULE_VERSION version;
        msg >> version;
        m_versions.push_back(version);
    }
    m_originalFiles.clear();
    for (msg >> result; result; msg >> result)
    {
        MODULE_VERSION_FILE file;
        msg >> file;
        file.szPath[_countof(file.szPath) - 1] = '\0';
        file.szName[_countof(file.szName) - 1] = '\0';
        m_originalFiles.push_back(file);
    }
    SMLog(SM_LOG_NOTIFY, "prepare patch completed : module version file count: %u",
          static_cast<unsigned>(m_originalFiles.size()));
    m_transfers.clear();
    const CERT_MODULE* module = m_arch->FindModuleByID(m_moduleID);
    if (module)
        m_valueFields[0].SetText(module->szName);
    char text[MAX_PATH];
    m_valueFields[1].SetTextInt(m_contentID);
    const MODULE_VERSION* latest = LatestVersion(m_moduleID, m_contentID);
    m_valueFields[2].SetTextInt(latest ? latest->dwVersion : 0);
    m_valueFields[3].SetTextInt(latest ? latest->dwVersion + 1 : 1);
    sprintf_s(text, "%.*s", latest ? sizeof(latest->szVersion) : 0, latest ? latest->szVersion : "");
    m_valueFields[4].SetText(text);
    m_description.SetText("");
    m_localFiles.clear();
    m_files.Clear();
    m_directories.Clear();
    m_groups.Reset();
    m_prepared=true;
    SetButtons(true, false, false, false);
}

void CModulePatchWindow::SetButtons(bool read, bool clear, bool analyze, bool upload)
{
    EnableWindow(m_buttons[0].GetHWnd(), read);
    EnableWindow(m_buttons[1].GetHWnd(), clear);
    EnableWindow(m_buttons[2].GetHWnd(), analyze);
    EnableWindow(m_buttons[3].GetHWnd(), upload);
}

void CModulePatchWindow::PopulateFiles(int group, const char* directory)
{
    m_files.Clear();
    for (Files::const_iterator it = m_localFiles.begin(); it != m_localFiles.end(); ++it)
        if ((group == 255 || group == it->ab527[0]) && (!directory || _stricmp(directory, it->szPath) == 0))
            m_files.AddFile(*it, it->b532 ? "TRUE" : "FALSE");
}

// 0x10004D30: display every file and expand the directories that contain files.
void CModulePatchWindow::RefreshFiles()
{
    m_directories.Clear();
    for (Files::const_iterator it = m_localFiles.begin(); it != m_localFiles.end(); ++it)
        m_directories.AddPath(it->szPath);
    PopulateFiles(255, NULL);
}

// 0x10003980
void CModulePatchWindow::ScanPatchFiles(unsigned& directories)
{
    std::list<std::string> paths;
    paths.push_back("");
    while (!paths.empty())
    {
        const std::string relative = paths.front();
        paths.pop_front();
        const std::string path = relative.empty() ? m_source : m_source + '\\' + relative;
        WIN32_FIND_DATAA data;
        const HANDLE find = FindFirstFileA((path + "\\*").c_str(), &data);
        if (find == INVALID_HANDLE_VALUE)
            continue;
        do
        {
            if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
                continue;
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                const std::string child = relative.empty() ? data.cFileName : relative + '\\' + data.cFileName;
                if (!(data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                {
                    paths.push_back(child);
                    ++directories;
                }
                continue;
            }
            if (relative.size() >= sizeof(((MODULE_VERSION_FILE*)0)->szPath) ||
                strlen(data.cFileName) >= sizeof(((MODULE_VERSION_FILE*)0)->szName))
                continue;
            MODULE_VERSION_FILE file = {0};
            strcpy_s(file.szName, data.cFileName);
            if (relative.empty())
                strcpy_s(file.szPath, "\\");
            else if (relative.size() + 2 < _countof(file.szPath))
                sprintf_s(file.szPath, "\\\\%s", relative.c_str());
            else
                continue;
            file.dwSize = data.nFileSizeLow;
            const CVersionCheck::FileGroup* group = m_checker.FindGroup(file.szName);
            if (group)
            {
                file.ab527[0] = static_cast<BYTE>(group->id);
                memcpy(file.ab527 + 1, &group->version, sizeof(group->version));
                m_groups.AddGroup(group->id, group->description);
            }
            SYSTEMTIME time;
            if (FileTimeToSystemTime(&data.ftLastWriteTime, &time))
            {
                const WORD fields[] = {time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond};
                memcpy(file.ab533, fields, sizeof(fields));
            }
            file.b532 = m_pack && !relative.empty() && m_checker.IsPackPath(file.szPath);
            m_localFiles.push_back(file);
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
}

LRESULT CModulePatchWindow::OnReadPatchData(WPARAM, LPARAM)
{
    if (!m_prepared) { Prepare(m_moduleID,m_contentID,m_pack); return 0; }
    DWORD attributes=GetFileAttributesA(m_source.c_str());
    if (attributes==INVALID_FILE_ATTRIBUTES || !(attributes&FILE_ATTRIBUTE_DIRECTORY)) {
        SMLog(SM_LOG_FATAL,"Patch source folder does not exist: %s",m_source.c_str()); return 0;
    }
    m_localFiles.clear();
    m_directories.Clear();
    m_groups.Reset();
    unsigned directories = 0;
    ScanPatchFiles(directories);
    bool unknown = false;
    for (Files::const_iterator it = m_localFiles.begin(); it != m_localFiles.end(); ++it)
        if (it->ab527[0] == 0)
            unknown = true;
    RefreshFiles();
    SetButtons(true, unknown, !unknown, false);
    SMLog(SM_LOG_NOTIFY, "all patch data is listed from local disk: directory : ^4%u^0, file : ^4%u",
          directories, static_cast<unsigned>(m_localFiles.size()));
    return 0;
}

// 0x10004180
LRESULT CModulePatchWindow::OnClearUnknown(WPARAM, LPARAM)
{
    const size_t originalCount = m_localFiles.size();
    for (Files::iterator it = m_localFiles.begin(); it != m_localFiles.end(); )
        if (it->ab527[0] == 0)
            it = m_localFiles.erase(it);
        else
            ++it;
    RefreshFiles();
    SetButtons(true, false, true, false);
    SMLog(SM_LOG_NOTIFY, "unknown group files are removed : ^4%u",
          static_cast<unsigned>(originalCount - m_localFiles.size()));
    return 0;
}

// 0x10004320 / 0x10004C30
LRESULT CModulePatchWindow::OnAnalyze(WPARAM, LPARAM)
{
    std::map<std::string, BYTE> previousGroups;
    for (Files::const_iterator it = m_originalFiles.begin(); it != m_originalFiles.end(); ++it)
        previousGroups.insert(std::make_pair(FileRelativePath(*it), it->ab527[0]));
    const size_t originalCount = m_localFiles.size();
    for (Files::iterator it = m_localFiles.begin(); it != m_localFiles.end(); )
    {
        const std::map<std::string, BYTE>::const_iterator prior = previousGroups.find(FileRelativePath(*it));
        if (prior != previousGroups.end() && prior->second != it->ab527[0])
        {
            SMLog(SM_LOG_WARNING, "removed(%d) : ^4%s^2%s", -1, it->szPath, it->szName);
            it = m_localFiles.erase(it);
        }
        else
            ++it;
    }
    RefreshFiles();
    SetButtons(true, false, false, !m_localFiles.empty());
    SMLog(SM_LOG_NOTIFY, "^4%u ^0files removed, ^4%u ^0files ready to upload",
          static_cast<unsigned>(originalCount - m_localFiles.size()),
          static_cast<unsigned>(m_localFiles.size()));
    if (m_localFiles.empty())
        SMLog(SM_LOG_WARNING, "there is no file to upload : ^2patch cancled");
    return 0;
}

// 0x10004580
LRESULT CModulePatchWindow::OnStartUpload(WPARAM, LPARAM)
{
    const MODULE_VERSION* latest = LatestVersion(m_moduleID, m_contentID);
    if (!latest)
    {
        SMLog(SM_LOG_FATAL, "cannot process patch : ^2there is no initial version");
        return 0;
    }
    std::string description;
    m_description.GetText(&description);
    if (description.empty())
    {
        SMLog(SM_LOG_FATAL, "cannot process patch : ^2need patch description");
        return 0;
    }
    if (m_localFiles.empty() || m_localFiles.size() > USHRT_MAX)
        return 0;

    MODULE_VERSION version = *latest;
    ++version.dwVersion;
    strncpy_s(version.szVersion, description.c_str(), _TRUNCATE);
    version.szDesc[0] = '\0';
    SetButtons(false, false, false, false);
    Files upload(m_localFiles);
    TransferPaths staged;
    const std::string targetRoot = m_destination + "\\patch_upload_temp\\";
    for (size_t index = 0; index < upload.size(); ++index)
    {
        MODULE_VERSION_FILE& file = upload[index];
        const std::string relative = FileRelativePath(file);
        const std::string target = targetRoot + relative;
        SMLog(SM_LOG_NOTIFY, "compress : ^3%s\\^4%s", file.szPath, file.szName);
        if (!CompressPatchFile(m_source + '\\' + relative, target, file.dwSize))
        {
            SMLog(SM_LOG_FATAL, "^2compress failed ^0: ^3%s\\^4%s", file.szPath, file.szName);
            SetButtons(true, false, false, true);
            return 0;
        }
        file.ab8[0] = version.ab0[4];
        file.ab8[1] = version.ab0[5];
        file.byModuleID = version.byModuleID;
        file.dwVersion = version.dwVersion;
        file.dwID = static_cast<DWORD>(index);
        file.byValid = 1;
        if (strlen(file.szPath) > 2)
            memmove(file.szPath, file.szPath + 2, strlen(file.szPath + 2) + 1);
        else
            strcpy_s(file.szPath, ".");
        staged[file.dwID] = target;
    }
    m_transfers.swap(staged);
    CMassiveMsg* msg = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    msg->SetOpcode(UploadManifest);
    *msg << version << static_cast<WORD>(upload.size());
    for (Files::const_iterator it = upload.begin(); it != upload.end(); ++it)
        *msg << *it;
    msg->SendTo(m_net->GetSessionID(), FALSE);
    return 0;
}

// 0x10005230
void CModulePatchWindow::ReceiveProgress(CMsg& msg)
{
    BYTE flags;
    BYTE stage;
    msg >> flags;
    if (flags & 1)
    {
        msg >> stage;
        if (stage == 1)
            SMLog(SM_LOG_NOTIFY, "^4start relay patch data to DownloadServer");
        else if (stage == 2)
        {
            WORD body, remaining;
            msg >> body >> remaining;
            SMLog(SM_LOG_NOTIFY, "relay patch data status : ^3%d - ^4%d", body, remaining);
        }
    }
    if (flags & 2)
    {
        msg >> stage;
        if (stage == 1)
            SMLog(SM_LOG_NOTIFY, "^4start recording patch data to db");
        else if (stage == 2)
        {
            BYTE percent;
            msg >> percent;
            SMLog(SM_LOG_NOTIFY, "recording patch data status : ^4%d^0%%%%", percent);
        }
    }
}

// 0x10005350
void CModulePatchWindow::ReceiveResult(CMsg& msg)
{
    BYTE result;
    msg >> result;
    if (result == 1)
    {
        SMLog(SM_LOG_NOTIFY, "patch upload is successfully completed");
        m_versions.clear();
        m_transfers.clear();
        RefreshModules();
    }
    else
    {
        BYTE reason;
        msg >> reason;
        const char* errors[] = { "", "relay server offline", "fail to tranfer patch data to relay server",
                                "service operating", "recording db failed" };
        if (reason > 0 && reason < _countof(errors))
            SMLog(SM_LOG_FATAL, "^2patch failed ^0: ^4%s", errors[reason]);
        m_activeFileSession=0; m_transfers.clear();
        SetButtons(true,false,false,!m_localFiles.empty());
    }
}

// 0x10005800
void CModulePatchWindow::SendRequestedFile(CMsg& msg)
{
    if (msg.GetUnreadSize() < 2 * sizeof(DWORD))
        return;
    DWORD id, offset;
    msg >> id >> offset;
    const TransferPaths::const_iterator path = m_transfers.find(id);
    if (path != m_transfers.end() && !m_activeFileSession &&
        msg.m_dwSessionID == m_net->GetSessionID())
    {
        SMLog(SM_LOG_NOTIFY, "start transfer file : ^4%s", path->second.c_str());
        if ((m_fileTransfer.m_dwFlags & FILETRANS_FLAG_SEND) &&
            m_fileTransfer.m_pEngine->SendFile(msg.m_dwSessionID, path->second, offset, -1))
        {
            m_activeFileSession = msg.m_dwSessionID;
            return;
        }
    }
    SMLog(SM_LOG_FATAL, "server requested to transfer abnormal file : %lu", id);
    CMsg* reply = m_net->AllocMsg(FileResponse);
    *reply << static_cast<BYTE>(0);
    m_net->SendMsg(reply);
}

// 0x100027E0: the original gives priority to the massive message, when present.
bool CModulePatchWindow::OnMsg(CMsg* msg, CMassiveMsg* massive)
{
    if (!m_net || !m_hWnd)
        return false;
    if (massive)
    {
        switch (massive->GetOpcode())
        {
        case ReceivedVersions:
            ReadVersions(*massive);
            return true;
        case ReceivedPrepare:
            ReadPreparedPatch(*massive);
            return true;
        default:
            return false;
        }
    }
    if (!msg)
        return true;
    switch (msg->GetOpcode())
    {
    case ReceivedUpload:
        {
            BYTE result;
            *msg >> result;
            if (result == 1)
                SMLog(SM_LOG_NOTIFY, "^4start upload patch data");
        }
        return true;
    case Progress:
        ReceiveProgress(*msg);
        return true;
    case Result:
        ReceiveResult(*msg);
        return true;
    case RequestFile:
        SendRequestedFile(*msg);
        return true;
    case FileStarted:
    case FileCompleted:
    case FileFailed:
        {
            if (msg->GetUnreadSize() < sizeof(DWORD) +
                (msg->GetOpcode() == FileCompleted ? sizeof(DWORD_PTR) : sizeof(DWORD)))
                return true;
            DWORD transfer;
            *msg >> transfer;
            DWORD_PTR context = ReadSessionEventContext(msg);
            if (!m_activeFileSession || transfer != m_activeFileSession || transfer != msg->m_dwSessionID)
                return true;
            if (msg->GetOpcode() == FileCompleted && context)
            {
                m_activeFileSession = 0;
                CMsg* reply = m_net->AllocMsg(FileResponse);
                *reply << static_cast<BYTE>(1);
                m_net->SendMsg(reply);
            }
            else if (msg->GetOpcode() == FileFailed)
            {
                m_activeFileSession = 0;
                m_transfers.clear();
                m_fileTransfer.OnFileFailed(transfer);
            }
        }
        return true;
    default:
        return false;
    }
}
