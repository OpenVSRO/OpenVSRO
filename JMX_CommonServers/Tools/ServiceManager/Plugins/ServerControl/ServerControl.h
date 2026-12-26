#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "ServerControlWindow.h"

// ServerControl plugin of the service manager console (SMPlugins\ServerControl.dll f847dbbf,
// 2009-12-10, PDB d:\WORK2005\BinOut\ServerControl.pdb). Its tab shows the server architecture
// of the division (one figure per division, shard and group of machines, with the state, the
// response time and the cords of every body), starts and stops server processes and services,
// raises an alarm when a body stops answering and changes shard data and service types.
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch), the
// connection to the division manager (g_pSMNet) and the log (SMLog).

// What CreatePlugin (0x10010EB0) keeps of sPluginCreateInfo.
extern ISMServerArchitecture*   g_pSMArch;      // 0x1005B470
extern ISMNet*                  g_pSMNet;       // 0x1005B474
extern IBSNet*                  g_pSMNetEngine; // 0x1005B47C  pNet->GetNetEngine(), never used
extern sSMCSetting*             g_pSMSetting;   // 0x1005B480

// The plugin object (vftable 0x100517D8, 5 slots; the global 0x1005B488).
class CServerControl : public ISMPlugin
{
public:
    // 0x10010F00 (the dynamic initializer of the global)
    CServerControl();
    // 0x10010F90 (deleting 0x10010F60)
    virtual ~CServerControl();

    // 0x10010FE0: names the tab "ServerControl" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10011020: the architecture view saves its layout and frees its figures.
    virtual void Destroy();                                                         // 1
    // 0x10011030
    virtual HWND GetHWnd();                                                         // 2
    // 0x10011040: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10010F80 (not referenced): the global.
    static CServerControl* GetInstance();

public:
    CServerControlWindow    m_Window;       // +4
};

extern CServerControl g_ServerControl;      // 0x1005B488
