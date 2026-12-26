#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

// SR_UserData plugin of the service manager console (SMPlugins\SR_UserData.dll 3969a06d,
// 2011-01-18). Its tab shows the data of a shard's users and characters from the shard DB: the
// pages USER, CHARACTER, ITEM, SKILL & MASTERY, GUILD, GUILD ITEM, TRAINING CAMP, QUEST, PET,
// Trijob Ranking and Siege Fortress of a 2010 tab window. Every request goes to the shard's
// SR_ShardManager through the division manager (0x7203 relay to the body
// CERT_SHARD::wManagerID with the inner opcodes 0x4001, 0x4002, 0x4008, 0x400C and 0x4010);
// the answers are massive messages (0x8002, 0x8008, 0x800C, 0x8010) and 0xB203 when the relay
// fails. The names of items, characters, skills and quests come from the console's
// SR_GameRefData folder (CRefDataMgr).
//
// The DLL exports only CreatePlugin (ISMPlugin.h). Everything it does with the console goes
// through the contract of ...\ServiceManager\Framework: the architecture (g_pSMArch), the
// connection to the division manager (g_pSMNet) and the log (SMLog). The console's network
// engine is kept in the framework's g_pBSNet, which the plugin's own copy of CMassiveMsg uses.
// Like the 2010 plugins it links the whole BSNet engine (January 2011: 42-slot CNetEngine,
// CMsgException) with its CRegistry without ever constructing a CNetEngine.

// The plugin object (vftable 0x100A5E18, 5 slots; the global 0x10100430).
class CSR_UserData : public ISMPlugin
{
public:
    // 0x1000E2A0 (the dynamic initializer of the global)
    CSR_UserData();
    // 0x1000E330 (deleting 0x1000E300)
    virtual ~CSR_UserData();

    // 0x1000E380: names the tab "SR_UserData" and creates the window. True, even when the
    // window could not be created (as every plugin of the console).
    virtual bool Create(sPluginCreateInfo* pInfo);                                  // 0
    // 0x1000E3C0: the window's Destroy (the reference data and the pages' lists).
    virtual void Destroy();                                                         // 1
    // 0x1000E240
    virtual HWND GetHWnd();                                                         // 2
    // 0x1000E3D0: the window's handler of the opcode, if any.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 3

    // 0x1000E320 (not referenced): the global.
    static CSR_UserData* GetInstance();

public:
    CMainWindow     m_Window;       // +4
};

extern CSR_UserData g_SRUserData;     // 0x10100430
