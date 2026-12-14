#pragma once
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerBody.h"
#include <string>
#include <stdlib.h>

inline bool MachineInstanceNumber(const std::string& value, unsigned long maximum, unsigned long* number)
{
    if (value.empty()) return false;
    for (size_t i = 0; i < value.size(); ++i)
        if (value[i] < '0' || value[i] > '9') return false;
    char* end = NULL;
    *number = strtoul(value.c_str(), &end, 10);
    return end && !*end && *number > 0 && *number <= maximum;
}

inline bool MachineInstancePath(const SERVER_BODY* body, std::string* path)
{
    if (!g_pSelfBody || !body || body->dwMachineID != g_pSelfBody->dwMachineID || !body->pModule)
        return false;
    char key[48];
    const char* group = NULL;
    if (strcmp(body->pModule->szName, "SR_GameServer") == 0) group = "GameServer";
    if (strcmp(body->pModule->szName, "AgentServer") == 0) group = "AgentServer";
    if (group)
    {
        sprintf_s(key, sizeof(key), "%sCount", group);
        std::map<std::string, std::string>::const_iterator countOption = g_ServerGlobals.mapExtra.find(key);
        if (countOption != g_ServerGlobals.mapExtra.end())
        {
            unsigned long count = 0;
            if (!MachineInstanceNumber(countOption->second, 65535, &count)) return false;
            bool found = false;
            for (unsigned long i = 1; i <= count; ++i)
            {
                sprintf_s(key, sizeof(key), "%s%lu_Port", group, i);
                std::map<std::string, std::string>::const_iterator portOption = g_ServerGlobals.mapExtra.find(key);
                unsigned long port = 0;
                if (portOption == g_ServerGlobals.mapExtra.end() || !MachineInstanceNumber(portOption->second, 65535, &port)) return false;
                sprintf_s(key, sizeof(key), "%s%lu_Path", group, i);
                std::map<std::string, std::string>::const_iterator pathOption = g_ServerGlobals.mapExtra.find(key);
                if (pathOption == g_ServerGlobals.mapExtra.end() || pathOption->second.empty()) return false;
                if (port != body->wPort) continue;
                if (found) return false;
                *path = pathOption->second;
                if (path->at(path->size()-1) != '\\' && path->at(path->size()-1) != '/') *path += "\\";
                *path += std::string(body->pModule->szName) + ".exe";
                found = true;
            }
            if (!found) return false;
        }
        else group = NULL;
    }
    if (!group)
    {
        sprintf_s(key, sizeof(key), "ProcessBody_%u", body->wID);
        std::map<std::string, std::string>::const_iterator it = g_ServerGlobals.mapExtra.find(key);
        if (it != g_ServerGlobals.mapExtra.end()) *path = it->second;
        else
        {
            // A legacy module-only command must never launch an arbitrary duplicate body.
            size_t copies = 0;
            for (ServerBodyList::const_iterator candidate = g_pServerBodyList->begin(); candidate != g_pServerBodyList->end(); ++candidate)
                if ((*candidate)->dwMachineID == body->dwMachineID && (*candidate)->byModuleID == body->byModuleID) ++copies;
            if (copies != 1) return false;
            *path = std::string(body->pModule->szName) + ".exe";
        }
    }
    if (!(path->size() > 1 && (*path)[1] == ':') && !(path->size() > 1 && (*path)[0] == '\\' && (*path)[1] == '\\'))
        *path = std::string(g_ServerGlobals.szModuleDir) + "\\" + *path;
    char full[MAX_PATH];
    DWORD count = GetFullPathNameA(path->c_str(), MAX_PATH, full, NULL);
    if (!count || count >= MAX_PATH) return false;
    *path = full;
    return true;
}
