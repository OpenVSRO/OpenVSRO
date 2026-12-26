#pragma once

#include <windows.h>

#include "Tools/ServiceManager/Framework/ISMNet.h"
#include "Tools/ServiceManager/Framework/ISMServerArchitecture.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "Tools/ServiceManager/Framework/SMLog.h"

// Public plugin contract of the service manager console (see ISMNet.h): what a plugin DLL
// exports and what the console passes to it.
//
// A plugin (SMPlugins\<name>.dll) exports only
//     bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)    ?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z
// The console (CFrameWindow::LoadPlugins, 0x4014C0) loads every DLL of SMPlugins whose security
// description "SMC_Plugin_<file name without extension>" the logged-in user has, calls
// CreatePlugin and, when it returns true, takes pInfo->pPlugin, keeps the module and puts the
// window of ISMPlugin::GetHWnd into a tab named pInfo->pszName. A DLL whose CreatePlugin returns
// false is freed.
//
// What every original plugin's CreatePlugin does with the structure (the same code in all of
// them): returns false when dwReserved is 1; keeps pArch, pNet, pNet->GetNetEngine(), pfnLog and
// pSetting in globals; constructs its plugin object, which stores itself in pPlugin, copies its
// name into pszName (strcpy_s with 260) and creates its window as a child of hParent from
// hPlugin.

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// A loaded plugin. The console calls slots 2 and 3 (and never deletes the object).
struct __declspec(novtable) ISMPlugin
{
    // Called by the plugin's own CreatePlugin.
    virtual bool Create(struct sPluginCreateInfo* pInfo) = 0;               // 0
    // Releases the plugin's window resources (not called by the console).
    virtual void Destroy() = 0;                                             // 1
    // The plugin's window (the console's tab page).
    virtual HWND GetHWnd() = 0;                                             // 2
    // A message of the division manager the console does not handle itself: pMsg, or pMassive
    // (pMsg NULL) for a massive message. True when the plugin used it; the console then stops
    // (except for 0xB203, which every plugin gets) and releases the message.
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive) = 0;   // 3
    virtual ~ISMPlugin() {}                                                 // 4
};

// Argument of CreatePlugin (0x28 bytes; built on the stack of CFrameWindow::LoadPlugins).
struct sPluginCreateInfo
{
    HWND                    hParent;        // +0   the tab window (CTabWindow, frame +0xA4)
    ISMNet*                 pNet;           // +4   the console's CSMNet (0x4ED6F0)
    ISMServerArchitecture*  pArch;          // +8   the console's CServerArchitecture (0x4ED010)
    sSMCSetting*            pSetting;       // +C   the console's settings (0x4ED1C0)
    DWORD                   dwReserved;     // +10  0; the plugins refuse to load when it is 1
    HINSTANCE               hConsole;       // +14  GetModuleHandle(NULL)
    HMODULE                 hPlugin;        // +18  the plugin DLL
    ISMPlugin*              pPlugin;        // +1C  out: the plugin object
    char*                   pszName;        // +20  in: the file name without extension, out:
                                            //      the tab name (buffer of MAX_PATH)
    PFN_SM_LOG              pfnLog;         // +24  log line to the console's log window
};

typedef bool (__cdecl* PFN_CREATE_PLUGIN)(sPluginCreateInfo* pInfo);

// Decorated name the console looks up with GetProcAddress.
#define SM_CREATE_PLUGIN_EXPORT "?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z"
