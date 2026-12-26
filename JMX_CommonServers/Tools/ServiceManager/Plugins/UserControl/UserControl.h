#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// UserControl plugin of the service manager console (SMPlugins\UserControl.dll 0c9561a1). Its tab
// lists the users logged in to the game (the division manager's content users, by user ID with
// the wildcards of the GlobalManager) and bans one of them: the division manager asks the user's
// AgentServer to throw him out (0x7200, 0x7201).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch: permission
// "ConcurrentUser_BAN", content and shard names), the connection to the division manager
// (g_pSMNet) and the log (SMLog). The console's network engine is kept in the framework's
// g_pBSNet, which the plugin's own copy of CMassiveMsg uses.
//
// Like Notice.dll the original links BSNet's whole engine (CNetEngine, sockets, proactors,
// threads) and never constructs it: the plugin has no connection of its own.

// What CreatePlugin (0x10001580) keeps of sPluginCreateInfo (g_pfnSMLog is 0x10081DD4 and
// g_pBSNet, pNet->GetNetEngine(), 0x10081DD8).
extern ISMServerArchitecture*   g_pSMArch;      // 0x10081DCC
extern ISMNet*                  g_pSMNet;       // 0x10081DD0
extern sSMCSetting*             g_pSMSetting;   // 0x10081DDC  never used

// The plugin object (vftable 0x1006FC98, 5 slots; the global 0x100C2E58).
class CUserControl : public ISMPlugin
{
public:
    // 0x100015D0 (the dynamic initializer of the global)
    CUserControl();
    // 0x10001660 (deleting 0x10001630)
    virtual ~CUserControl();

    // 0x100016B0: the common controls, the tab name "UserControl" and the window.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001710: frees the users of the last query.
    virtual void Destroy();                                                         // 1
    // 0x10001570
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001720: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10001650 (not referenced): the global.
    static CUserControl* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CUserControl g_UserControl;  // 0x100C2E58
