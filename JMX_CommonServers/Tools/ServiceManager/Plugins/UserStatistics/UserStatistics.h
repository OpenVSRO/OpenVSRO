#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// UserStatistics plugin of the service manager console (SMPlugins\UserStatistics.dll e94c72d6,
// 2008-11-06). Its tab draws the user count of the division and of each of its shards over
// time, read once a second from the console's architecture (SM_DIVISION_STATUS /
// SM_SHARD_STATUS, which the console fills from the division manager's 0xB204). The numbers
// are only shown with the security description "Detail_Statistics".
//
// The DLL exports only CreatePlugin (ISMPlugin.h). It sends no message and handles none; it uses
// only the architecture (g_pSMArch).

// What CreatePlugin (0x10005BD0) keeps of sPluginCreateInfo (g_pfnSMLog is 0x1003D108).
extern ISMServerArchitecture*   g_pSMArch;      // 0x1003D100
extern ISMNet*                  g_pSMNet;       // 0x1003D104  never used
extern IBSNet*                  g_pSMNetEngine; // 0x1003D10C  pNet->GetNetEngine(), never used
extern sSMCSetting*             g_pSMSetting;   // 0x1003D110  never used

// The plugin object (vftable 0x10036B88, 5 slots; the global 0x1003D118).
class CUserStatistics : public ISMPlugin
{
public:
    // 0x10005C20 (the dynamic initializer of the global)
    CUserStatistics();
    // 0x10005CB0 (deleting 0x10005C80)
    virtual ~CUserStatistics();

    // 0x10005D00: names the tab "UserStatistics" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10005D40: the window's Destroy.
    virtual void Destroy();                                                         // 1
    // 0x10005BC0
    virtual HWND GetHWnd();                                                         // 2
    // 0x10005D50: false (no message is handled).
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10005CA0 (not referenced): the global.
    static CUserStatistics* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CUserStatistics g_UserStatistics;    // 0x1003D118
