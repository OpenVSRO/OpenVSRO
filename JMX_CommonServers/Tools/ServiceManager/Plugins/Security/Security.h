#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// Security plugin of the service manager console (SMPlugins\Security.dll b9f507c7, 2008-11-06).
// Its tab has two pages: "User Security" lists the console's accounts (_QueryUser, 0x7400) and
// adds, deletes or edits one (0x7401..0x7403, the dialog "User Property"); "Security
// Description" shows the security descriptions, the security groups and the descriptions
// assigned to the selected group, and adds, deletes, edits, assigns or unassigns a description
// (0x7300, 0x7301, 0x7307, 0x7304, 0x7305). Adding or deleting a group is blocked. The division
// manager answers each job and sends the refreshed security data (0x3306), which the console's
// architecture keeps and the page shows again.
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch: the
// security descriptions, groups and assignments, IsSecurityGroupAllowed, FindSecurityGroup),
// the connection to the division manager (g_pSMNet) and the log (SMLog). The console's network
// engine is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses to
// read the massive user list.
//
// Like Notice.dll the original links BSNet's whole engine (CNetEngine, sockets, proactors,
// threads) and never constructs it: the plugin has no connection of its own.

// What CreatePlugin (0x100012F0) keeps of sPluginCreateInfo (g_pfnSMLog is 0x10084DD4 and
// g_pBSNet, pNet->GetNetEngine(), 0x10084DD8).
extern ISMServerArchitecture*   g_pSMArch;      // 0x10084DCC
extern ISMNet*                  g_pSMNet;       // 0x10084DD0
extern sSMCSetting*             g_pSMSetting;   // 0x10084DDC (not read)

// The plugin object (vftable 0x10071AE0, 5 slots; the global 0x100C5E58).
class CSecurity : public ISMPlugin
{
public:
    // 0x10001340 (the dynamic initializer of the global)
    CSecurity();
    // 0x100013D0 (deleting 0x100013A0)
    virtual ~CSecurity();

    // 0x10001420: the tab name "Security" and the window.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001460: nothing.
    virtual void Destroy();                                                         // 1
    // 0x100012E0
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001470: the pages' handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x100013C0 (not referenced): the global.
    static CSecurity* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CSecurity g_Security;        // 0x100C5E58
