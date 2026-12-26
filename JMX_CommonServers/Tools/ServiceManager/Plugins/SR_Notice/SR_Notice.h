#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// SR_Notice plugin of the service manager console (SMPlugins\SR_Notice.dll 61fd10c9,
// 2008-11-06). Its tab sends a notice to the game: the text goes to the shard manager of one
// shard, or of every shard, which passes it to its game servers as a notice chat message.
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch), the
// connection to the division manager (g_pSMNet) and the log (SMLog).

// What CreatePlugin (0x10003180) keeps of sPluginCreateInfo (g_pfnSMLog is 0x100410C8).
extern ISMServerArchitecture*   g_pSMArch;      // 0x100410C0
extern ISMNet*                  g_pSMNet;       // 0x100410C4
extern IBSNet*                  g_pSMNetEngine; // 0x100410CC  pNet->GetNetEngine(), never used
extern sSMCSetting*             g_pSMSetting;   // 0x100410D0  never used

// The plugin object (vftable 0x10039A98, 5 slots; the global 0x100410D8).
class CSR_Notice : public ISMPlugin
{
public:
    // 0x100031D0 (the dynamic initializer of the global)
    CSR_Notice();
    // 0x10003260 (deleting 0x10003230)
    virtual ~CSR_Notice();

    // 0x100032B0: names the tab "SR_Notice" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x100032F0: nothing.
    virtual void Destroy();                                                         // 1
    // 0x10003170
    virtual HWND GetHWnd();                                                         // 2
    // 0x10003300: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10003250 (not referenced): the global.
    static CSR_Notice* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CSR_Notice g_SRNotice;       // 0x100410D8
