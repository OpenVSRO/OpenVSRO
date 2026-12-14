#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>
#include "../include/SMCPlugin.h"

class CSMArchStore;

struct sLoadedPlugin
{
    HMODULE     hModule;
    IPlugin*    pPlugin;
    std::string strName;
};

class CPluginLoader
{
public:
    CPluginLoader();
    ~CPluginLoader();

    void LoadAll(HWND hTabParent, HINSTANCE hAppModule, const char* pszAppDir,
                 sSMCAppConfig* pAppConfig, CSMArchStore* pServerArch, ISMNet* pNet,
                 PFN_SMCLog pfnLog);
    void UnloadAll();

    bool DispatchPacket(WORD wOpcode, const BYTE* pData, WORD wSize);

    const std::vector<sLoadedPlugin>& GetPlugins() const { return m_plugins; }

private:
    std::vector<sLoadedPlugin> m_plugins;
};
