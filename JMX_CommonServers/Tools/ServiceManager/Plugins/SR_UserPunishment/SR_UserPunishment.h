#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// SR_UserPunishment plugin of the service manager console (SMPlugins\SR_UserPunishment.dll
// 79bb1ac6). Its tab has two pages: "UserList" lists the game accounts of the account DB (by ID,
// the blocked ones or the ones whose block expired, 0x7405) and "Punishment" (only with the
// permission "Punishment") shows the punishments of an account (0x7407) and registers or updates
// one (the massive 0x7408), and mails the user through MailSender.dll and SMC_Punishment.cfg.
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch: permission
// "Punishment", shards), the connection to the division manager (g_pSMNet: the plain requests,
// and the session of the division manager for the massive request), the settings (g_pSMSetting:
// the console's folder and the logged-in user ID) and the log (SMLog). The console's network
// engine is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses to
// read the massive answers and to send the massive request.
//
// Like Notice.dll the original links BSNet's whole engine (CNetEngine, sockets, proactors,
// threads) and never constructs it: the plugin has no connection of its own.

// What CreatePlugin (0x10009B80) keeps of sPluginCreateInfo (g_pfnSMLog is 0x1008ADA4 and
// g_pBSNet, pNet->GetNetEngine(), 0x1008ADA8).
extern ISMServerArchitecture*   g_pSMArch;      // 0x1008AD9C
extern ISMNet*                  g_pSMNet;       // 0x1008ADA0
extern sSMCSetting*             g_pSMSetting;   // 0x1008ADAC

// The plugin object (vftable 0x10078110, 5 slots; the global 0x100CBE28).
class CSR_UserPunishment : public ISMPlugin
{
public:
    // 0x10009BD0 (the dynamic initializer of the global)
    CSR_UserPunishment();
    // 0x10009C60 (deleting 0x10009C30)
    virtual ~CSR_UserPunishment();

    // 0x10009CB0: the tab name "SR_UserPunishment" and the window.
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x10009CF0: frees the accounts of the user list.
    virtual void Destroy();                                                         // 1
    // 0x10009B70
    virtual HWND GetHWnd();                                                         // 2
    // 0x10009D00: the pages' handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x10009C50 (not referenced): the global.
    static CSR_UserPunishment* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CSR_UserPunishment g_SRUserPunishment;   // 0x100CBE28
