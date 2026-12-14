#pragma once

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "ServerFramework/FileTransMgr.h"
#include "ServerFramework/Win32Control.h"
#include "ModuleTreeWindow.h"
#include "ModuleVersionFileDirectoryWindow.h"
#include "ModuleVersionFileGroupListWindow.h"
#include "ModuleVersionFileListWindow.h"
#include "VersionCheck.h"

// ModulePatch.dll: vftable 0x1008A278, constructor 0x100015E0.
class CWin32Control_Static : public ServerFramework::CWin32Control_Base
{
public:
    virtual ~CWin32Control_Static();
};

// ModulePatch.dll, vftable 0x1008A2D4.
class CModulePatchWindow : public ServerFramework::CWindowBase
{
public:
    CModulePatchWindow();
    virtual ~CModulePatchWindow();
    bool Create(const sPluginCreateInfo& info);
    void Destroy();
    bool OnMsg(CMsg* msg, ServerFramework::CMassiveMsg* massive);

private:
    typedef std::vector<MODULE_VERSION> Versions;
    typedef std::vector<MODULE_VERSION_FILE> Files;
    typedef std::map<DWORD, std::string> TransferPaths;

    LRESULT OnPaint(WPARAM, LPARAM);
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    LRESULT OnReadPatchData(WPARAM, LPARAM);
    LRESULT OnClearUnknown(WPARAM, LPARAM);
    LRESULT OnAnalyze(WPARAM, LPARAM);
    LRESULT OnStartUpload(WPARAM, LPARAM);
    LRESULT OnPrepareTimer(WPARAM, LPARAM);

    void RefreshModules();
    void RefreshFiles();
    void PopulateFiles(int group, const char* directory);
    void ReadVersions(ServerFramework::CMassiveMsg& msg);
    void ReadPreparedPatch(ServerFramework::CMassiveMsg& msg);
    void Prepare(BYTE module, BYTE content, bool pack);
    void SetButtons(bool read, bool clear, bool analyze, bool upload);
    void ScanPatchFiles(unsigned& directories);
    const MODULE_VERSION* LatestVersion(BYTE module, BYTE content) const;
    void ReceiveProgress(CMsg& msg);
    void ReceiveResult(CMsg& msg);
    void SendRequestedFile(CMsg& msg);

    CModuleTreeWindow m_modules;
    CModuleVersionFileListWindow m_files;
    CModuleVersionFileGroupListWindow m_groups;
    CModuleVersionFileDirectoryWindow m_directories;
    CVersionCheck m_checker;
    ISMNet* m_net;
    ISMServerArchitecture* m_arch;
    HINSTANCE m_instance;
    HFONT m_font;
    CWin32Control_Static m_valueFields[5];
    CWin32Control_Static m_fieldLabels[4];
    ServerFramework::CWin32Control_EditBox m_description;
    ServerFramework::CWin32Control_Button m_buttons[4];
    CWin32Control_Static m_arrows[3];
    std::string m_source;
    std::string m_destination;
    Versions m_versions;
    Files m_originalFiles;
    Files m_localFiles;
    TransferPaths m_transfers;
    BYTE m_moduleID;
    BYTE m_contentID;
    bool m_pack;
    CFileTransMgrDefault m_fileTransfer;
    DWORD m_activeFileSession;
    bool m_preparing;
    bool m_prepared;
    DWORD m_prepareTick;
};
