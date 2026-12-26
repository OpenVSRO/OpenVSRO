#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// Notice plugin of the service manager console (SMPlugins\Notice.dll ebb11a47, 2008-11-06). Its
// tab edits the articles of a content (the _Notice table of the division DB, the notices of the
// game's launcher): it queries the articles of the chosen content and adds, edits and deletes
// them through the division manager (0x7206..0x7209).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch), the
// connection to the division manager (g_pSMNet) and the log (SMLog). The console's network
// engine is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses.
//
// The original also links the whole BSNet engine (CNetEngine, its sockets, proactors and
// threads) but never constructs it: no code or data refers to the constructor or the vftable of
// CNetEngine (0x10018E60, 0x1006D5EC). The plugin has no connection of its own; every message
// goes through ISMNet.

// What CreatePlugin (0x10003C40) keeps of sPluginCreateInfo (g_pfnSMLog is 0x1007DC94 and
// g_pBSNet, pNet->GetNetEngine(), 0x1007DC98).
extern ISMServerArchitecture*   g_pSMArch;      // 0x1007DC8C
extern ISMNet*                  g_pSMNet;       // 0x1007DC90
extern sSMCSetting*             g_pSMSetting;   // 0x1007DC9C  never used

// The plugin object (vftable 0x1006CC2C, 5 slots; the global 0x100BED18).
class CNotice : public ISMPlugin
{
public:
    // 0x10003C90 (the dynamic initializer of the global)
    CNotice();
    // 0x10003D20 (deleting 0x10003CF0)
    virtual ~CNotice();

    // 0x10003D70: names the tab "Notice" and creates the window. True.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10003DB0: frees the articles of the list.
    virtual void Destroy();                                                         // 1
    // 0x10003C30
    virtual HWND GetHWnd();                                                         // 2
    // 0x10003DC0: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10003D10 (not referenced): the global.
    static CNotice* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CNotice g_Notice;            // 0x100BED18
