#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// CAS plugin of the service manager console (SMPlugins\CAS.dll 114f6433, 2008-11-06): the GM
// calls of the "Customer Assistance Service". Its tab has the pages
// - "CAS Process": the waiting list of the CAS items (0x7413 / 0xB413, kept up to date by the
//   notifications 0x3415), taking charge of an item and processing it (the massive 0x3414), and
//   the online state of its characters and a GM call to them (through the shard manager, 0x7203
//   with 0x4009 / 0x400A);
// - "Direct GM Call": a GM call to any online character of a shard;
// - "Search Previous": the CAS items of a period (0x7419 / 0xB419);
// - "GMCall Search": the GM call chat logs of a period (0x741B / 0xB41B);
// - "Statistics", only with the permission "CAS_Statistics" (0x741A / 0xB41A).
// A GM call opens a chat dialog (CGMCallDlg) per session (0x7416 / 0xB416 / 0x3417); its log is
// saved when the session ends (the massive 0x7418 / 0xB418).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch: shards,
// permissions), the connection to the division manager (g_pSMNet: the plain requests, and the
// session of the division manager for the massive requests), the settings (g_pSMSetting: the
// logged-in user ID, the GM name of the items) and the log (SMLog). The console's network engine
// is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses.
//
// Like Notice.dll the original links BSNet's whole engine (CNetEngine, sockets, proactors,
// threads) and never constructs it: the plugin has no connection of its own.

// What CreatePlugin (0x10001010) keeps of sPluginCreateInfo (g_pfnSMLog is 0x10092DBC and
// g_pBSNet, pNet->GetNetEngine(), 0x10092DC0).
extern ISMServerArchitecture*   g_pSMArch;      // 0x10092DB4
extern ISMNet*                  g_pSMNet;       // 0x10092DB8
extern sSMCSetting*             g_pSMSetting;   // 0x10092DC4

// 0x10092DB0: the plugin's window, where the chat dialogs post CAS_WM_REMOVE_GMCALL.
extern HWND g_hCASWnd;

// The plugin object (vftable 0x1007EA90, 5 slots; the global 0x100D3E40).
class CCAS : public ISMPlugin
{
public:
    // 0x10001060 (the dynamic initializer of the global)
    CCAS();
    // 0x100010F0 (deleting 0x100010C0)
    virtual ~CCAS();

    // 0x10001140: the tab name "CAS" and the window, with the logged-in user ID.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001220: empties the lists and closes the GM calls.
    virtual void Destroy();                                                         // 1
    // 0x10001000
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001230: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x100010E0 (not referenced): the global.
    static CCAS* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CCAS g_CAS;  // 0x100D3E40
