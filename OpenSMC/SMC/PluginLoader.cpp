#include "PluginLoader.h"
#include "SMArchStore.h"
#include "BSNet/Msg.h"
#include <stdio.h>
#include <string.h>

CPluginLoader::CPluginLoader()
{
}

CPluginLoader::~CPluginLoader()
{
    UnloadAll();
}

void CPluginLoader::LoadAll(HWND hTabParent, HINSTANCE hAppModule, const char* pszAppDir,
                            sSMCAppConfig* pAppConfig, CSMArchStore* pServerArch, ISMNet* pNet,
                            PFN_SMCLog pfnLog)
{
    char szSearchDir[MAX_PATH] = { 0 };
    if (pszAppDir && pszAppDir[0])
        sprintf_s(szSearchDir, sizeof(szSearchDir), "%s\\SMPlugins", pszAppDir);
    else
        strcpy_s(szSearchDir, sizeof(szSearchDir), ".\\SMPlugins");

    char szPattern[MAX_PATH] = { 0 };
    sprintf_s(szPattern, sizeof(szPattern), "%s\\*.dll", szSearchDir);

    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(szPattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return;

    do
    {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        char szPluginName[MAX_PATH] = { 0 };
        _splitpath_s(fd.cFileName, NULL, 0, NULL, 0, szPluginName, sizeof(szPluginName), NULL, 0);

        if (strstr(fd.cFileName, "d.dll") != NULL)
        {
            size_t len = strlen(szPluginName);
            if (len > 0 && szPluginName[len - 1] == 'd')
                szPluginName[len - 1] = '\0';
        }

        if (pServerArch)
        {
            char szPerm[MAX_PATH] = { 0 };
            sprintf_s(szPerm, sizeof(szPerm), "SMC_Plugin_%s", szPluginName);
            if (pServerArch->HasSettingDefined(szPerm) && !pServerArch->HasSecuritySetting(szPerm))
            {
                if (pfnLog)
                {
                    char szLog[512] = { 0 };
                    sprintf_s(szLog, sizeof(szLog),
                        "permission denied, plugin: %s, SecurityDesc: %s",
                        fd.cFileName, szPerm);
                    pfnLog(SMC_LOG_WARNING, szLog);
                }
                continue;
            }
        }

        char szPath[MAX_PATH] = { 0 };
        sprintf_s(szPath, sizeof(szPath), "%s\\%s", szSearchDir, fd.cFileName);

        HMODULE hMod = LoadLibraryA(szPath);
        if (!hMod)
            continue;

        PFN_CreatePlugin pfnCreate = (PFN_CreatePlugin)GetProcAddress(
            hMod, "?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z");
        if (!pfnCreate)
        {
            FreeLibrary(hMod);
            continue;
        }

        char szOutName[MAX_PATH] = { 0 };
        strcpy_s(szOutName, sizeof(szOutName), szPluginName);

        sPluginCreateInfo info = { 0 };
        info.hParentWnd    = hTabParent;
        info.pNet          = pNet;
        info.pServerArch   = pServerArch;
        info.pAppConfig    = pAppConfig;
        info.nMode         = 0;
        info.hAppModule    = hAppModule;
        info.hPluginModule = hMod;
        info.pOutPlugin    = NULL;
        info.pszOutName    = szOutName;
        info.pfnLog        = pfnLog;

        if (!pfnCreate(&info) || !info.pOutPlugin)
        {
            FreeLibrary(hMod);
            continue;
        }

        if (pfnLog)
        {
            char szLog[512] = { 0 };
            sprintf_s(szLog, sizeof(szLog), "plugin loaded : ^4%s", fd.cFileName);
            pfnLog(SMC_LOG_NOTIFY, szLog);
        }

        sLoadedPlugin entry;
        entry.hModule = hMod;
        entry.pPlugin = info.pOutPlugin;
        entry.strName = szOutName[0] ? szOutName : szPluginName;
        m_plugins.push_back(entry);
    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);
}

bool CPluginLoader::DispatchPacket(WORD wOpcode, const BYTE* pData, WORD wSize)
{
    if (m_plugins.empty())
        return false;

    CMsg msg;
    msg.Reset();
    msg.SetOpcode(wOpcode);
    if (pData && wSize > 0)
        msg.WriteBytes(pData, wSize);
    msg.m_wReadPos = MSG_HEADER_SIZE;

    bool bHandled = false;
    for (size_t i = 0; i < m_plugins.size(); ++i)
    {
        if (!m_plugins[i].pPlugin)
            continue;

        msg.m_wReadPos = MSG_HEADER_SIZE;
        if (m_plugins[i].pPlugin->OnMsg(&msg, NULL))
        {
            bHandled = true;
            continue;
        }

        msg.m_wReadPos = MSG_HEADER_SIZE;
        if (m_plugins[i].pPlugin->OnMsg(NULL, &msg))
            bHandled = true;
    }
    return bHandled;
}

void CPluginLoader::UnloadAll()
{
    for (size_t i = 0; i < m_plugins.size(); ++i)
    {
        if (m_plugins[i].pPlugin)
        {
            HWND hPluginWnd = m_plugins[i].pPlugin->GetWindowHandle();
            m_plugins[i].pPlugin->Cleanup();
            if (hPluginWnd && IsWindow(hPluginWnd))
                DestroyWindow(hPluginWnd);
        }
        if (m_plugins[i].hModule)
            FreeLibrary(m_plugins[i].hModule);
    }
    m_plugins.clear();
}
