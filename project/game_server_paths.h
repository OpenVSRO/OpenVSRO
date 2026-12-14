#pragma once
#include "ServerFramework/ServerConfig.h"
#include <string>

// Configured roots contain Data/ and Script/ respectively. Relative paths resolve
// against the instance executable, never against an unrelated launch directory.
inline std::string GameServerConfiguredRoot(const char* key)
{
    std::map<std::string, std::string>::const_iterator it = g_ServerGlobals.mapExtra.find(key);
    std::string root = it == g_ServerGlobals.mapExtra.end() ? "" : it->second;
    if (root.empty()) root = g_ServerGlobals.szModuleDir;
    else if (!(root.size() > 1 && root[1] == ':') && !(root.size() > 1 && root[0] == '\\' && root[1] == '\\'))
        root = std::string(g_ServerGlobals.szModuleDir) + "\\" + root;
    char absolute[MAX_PATH];
    DWORD length = GetFullPathNameA(root.c_str(), MAX_PATH, absolute, NULL);
    if (!length || length >= MAX_PATH) return "";
    root = absolute;
    if (root[root.size() - 1] != '\\' && root[root.size() - 1] != '/') root += "\\";
    return root;
}
inline std::string GameServerDataDirectory()
{
    return GameServerConfiguredRoot("MapDataPath") + "Data\\";
}
inline std::string GameServerScriptDirectory()
{
    return GameServerConfiguredRoot("ScriptDataPath") + "Script\\VIETNAM\\";
}
