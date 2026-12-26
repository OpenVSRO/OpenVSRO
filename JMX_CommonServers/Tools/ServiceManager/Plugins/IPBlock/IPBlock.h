#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// IPBlock plugin of the service manager console (SMPlugins\IPBlock.dll 434080e7, 2008-11-06).
// Its tab is named "Login IP": a list of IP ranges ("Idx", "IP [Begin]", "IP [End]", "GM",
// "Issue Date", "ISP Name", "Description") with an IP type combo box, an IP address and the
// buttons "Query", "Clear" and "Copy To Clipboard".
//
// The original is an unfinished tool: it sends no message to the division manager and handles
// none (its window's handler table stays empty), "Query" only disables the IP type combo box and
// reads the controls, the IP type combo box is never filled and nothing adds a row to the list.
// The insert dialog ("New IP Block", CInsertIPDlg) and its range checks are compiled in but no
// code opens it (CMainWindow::InsertIP has no caller).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Like every plugin it keeps the contract of
// ...\ServiceManager\Framework in globals, although only the log (SMLog) is used.

// What CreatePlugin (0x10001DB0) keeps of sPluginCreateInfo (g_pfnSMLog is 0x100421E0).
extern ISMServerArchitecture*   g_pSMArch;      // 0x100421D8  never used
extern ISMNet*                  g_pSMNet;       // 0x100421DC  never used
extern IBSNet*                  g_pSMNetEngine; // 0x100421E4  pNet->GetNetEngine(), never used
extern sSMCSetting*             g_pSMSetting;   // 0x100421E8  never used

// The plugin object (vftable 0x1003AA6C, 5 slots; the global 0x100421F0).
class CLoginIP : public ISMPlugin
{
public:
    // 0x10001E00 (the dynamic initializer of the global)
    CLoginIP();
    // 0x10001E90 (deleting 0x10001E60)
    virtual ~CLoginIP();

    // 0x10001EE0: names the tab "Login IP", creates the window and keeps the console's login.
    // True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001F40: empties the list.
    virtual void Destroy();                                                         // 1
    // 0x10001DA0
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001F50: the window's handler of the opcode (it has none).
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10001E80 (not referenced): the global.
    static CLoginIP* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CLoginIP g_LoginIP;          // 0x100421F0
