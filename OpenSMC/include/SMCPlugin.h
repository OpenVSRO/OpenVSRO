#pragma once

#include <winsock2.h>
#include <windows.h>

class ISMArchProvider;
class ISMNet;
class CMsg;

enum eSMCLogType
{
    SMC_LOG_NOTIFY  = 0x00000000,
    SMC_LOG_WARNING = 0x01000000,
    SMC_LOG_FATAL   = 0x02000000
};

// Original SMC.exe log callback [0x4ed004]: non-variadic (DWORD dwTypeFlags, const char* pszText)
typedef void (__cdecl* PFN_SMCLog)(DWORD dwTypeFlags, const char* pszText);

// Original SMC.exe global config struct (0x4ed1c0)
struct sSMCAppConfig
{
    BYTE  opaqueConfig[0x104];       // +0x000..+0x103
    char  szDivisionIP[0x104];       // +0x104..+0x207
    WORD  wDivisionPort;             // +0x208..+0x209
    WORD  wPad20A;                   // +0x20A..+0x20B
    BOOL  bApplyAutoStartService;    // +0x20C
};

// Binary-compatible with original SMC.exe IPlugin / CServerControl (vftable 0x100517d8):
//   +0x00 Init(sPluginCreateInfo*)
//   +0x04 Cleanup()
//   +0x08 GetWindowHandle()
//   +0x0C OnMsg(CMsg* pGlobalMsg, CMsg* pPluginMsg)
//   +0x10 ~IPlugin()
class IPlugin
{
public:
    virtual bool Init(struct sPluginCreateInfo* pInfo) = 0;           // +0x00
    virtual void Cleanup() = 0;                                       // +0x04
    virtual HWND GetWindowHandle() const = 0;                         // +0x08
    virtual bool OnMsg(CMsg* pGlobalMsg, CMsg* pPluginMsg) = 0;       // +0x0C
    virtual ~IPlugin() {}                                             // +0x10

    // Convenience helper for OpenSMC plugins
    virtual const char* GetName() const { return ""; }                // +0x14
};

// Exact 40-byte (0x28) struct passed to ?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z
struct sPluginCreateInfo
{
    HWND             hParentWnd;     // +0x00
    ISMNet*          pNet;           // +0x04
    ISMArchProvider* pServerArch;    // +0x08
    sSMCAppConfig*   pAppConfig;     // +0x0C
    int              nMode;          // +0x10 (0 = normal, 1 = rejected by original plugins)
    HINSTANCE        hAppModule;     // +0x14 (GetModuleHandleA(NULL))
    HMODULE          hPluginModule;  // +0x18 (DLL HMODULE)
    IPlugin*         pOutPlugin;     // +0x1C (output: plugin instance)
    char*            pszOutName;     // +0x20 (output: plugin name buffer, 0x104 bytes)
    PFN_SMCLog       pfnLog;         // +0x24 (log callback)
};

C_ASSERT(sizeof(sPluginCreateInfo) == 40);
C_ASSERT(FIELD_OFFSET(sSMCAppConfig, bApplyAutoStartService) == 0x20C);

typedef bool (__cdecl* PFN_CreatePlugin)(sPluginCreateInfo* pInfo);
