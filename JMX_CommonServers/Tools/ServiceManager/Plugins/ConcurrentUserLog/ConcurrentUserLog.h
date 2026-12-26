#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// ConcurrentUserLog plugin of the service manager console (SMPlugins\ConcurrentUserLog.dll
// b8ae7b2b, 2008-11-06). Its tab shows the concurrent user log of the division DB
// (_GetConcurrentUserLog): for one shard, or for all shards side by side, the user count of every
// period ("Per Hour", "Per Day", "Per Week", "Per Month") between two times. It asks the division
// manager with 0x7412 and fills the list from the massive answer 0xB412.
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch, the shard
// list and names), the connection to the division manager (g_pSMNet) and the log (SMLog, never
// called). The console's network engine is kept in the framework's g_pBSNet, which the plugin's
// own copy of CMassiveMsg uses. Like Notice.dll it links the whole BSNet engine without ever
// constructing a CNetEngine.

// What CreatePlugin (0x10001010) keeps of sPluginCreateInfo (g_pfnSMLog is 0x10081C94 and
// g_pBSNet, pNet->GetNetEngine(), 0x10081C98).
extern ISMServerArchitecture*   g_pSMArch;      // 0x10081C8C
extern ISMNet*                  g_pSMNet;       // 0x10081C90
extern sSMCSetting*             g_pSMSetting;   // 0x10081C9C  never used

// The plugin object (vftable 0x1006FA10, 5 slots; the global 0x100C2D18).
class CConcurrentUserLog : public ISMPlugin
{
public:
    // 0x10001060 (the dynamic initializer of the global)
    CConcurrentUserLog();
    // 0x100010F0 (deleting 0x100010C0)
    virtual ~CConcurrentUserLog();

    // 0x10001140: names the tab "ConcurrentUserLog" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001180: nothing.
    virtual void Destroy();                                                         // 1
    // 0x10001000
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001190: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x100010E0 (not referenced): the global.
    static CConcurrentUserLog* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CConcurrentUserLog g_ConcurrentUserLog;  // 0x100C2D18
