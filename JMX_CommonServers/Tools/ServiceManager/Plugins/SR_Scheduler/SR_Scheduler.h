#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// SR_Scheduler plugin of the service manager console (SMPlugins\SR_Scheduler.dll 688981b4,
// 2010-12-02). Its tab edits the schedules of a shard (_RefScheduleDefine and _Schedule of the
// shard DB, which the shard's SR_ShardManager runs) and shows their log (_LogSchedule): the pages
// "Schedule Controler" (CScheduleControler) and "Schedule Log" (CScheduleLog) of a 2010 tab
// window. Every request goes to the shard's SR_ShardManager through the division manager
// (0x7203 relay to the body CERT_SHARD::wManagerID); the answers are massive messages
// (0x8019, 0x801A, 0x801B, 0x8020).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch), the
// connection to the division manager (g_pSMNet) and the log (SMLog). The console's network
// engine is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses.
// Like the 2010 plugins it links the whole BSNet engine (with its CRegistry) without ever
// constructing a CNetEngine, and the message readers throw CMsgException.

// What CreatePlugin (0x10001300) keeps of sPluginCreateInfo (g_pfnSMLog is 0x10091024 and
// g_pBSNet, pNet->GetNetEngine(), 0x10091028).
extern ISMServerArchitecture*   g_pSMArch;      // 0x1009101C
extern ISMNet*                  g_pSMNet;       // 0x10091020
extern sSMCSetting*             g_pSMSetting;   // 0x1009102C  never used

// The plugin object (vftable 0x1007DAD4, 5 slots; the global 0x100D20A8).
class CSR_Scheduler : public ISMPlugin
{
public:
    // 0x10001350 (the dynamic initializer of the global)
    CSR_Scheduler();
    // 0x100013E0 (deleting 0x100013B0)
    virtual ~CSR_Scheduler();

    // 0x10001430: names the tab "SR_Scheduler" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10001470: nothing.
    virtual void Destroy();                                                         // 1
    // 0x100012F0
    virtual HWND GetHWnd();                                                         // 2
    // 0x10001480: the pages' handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x100013D0 (not referenced): the global.
    static CSR_Scheduler* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CSR_Scheduler g_SRScheduler;     // 0x100D20A8
