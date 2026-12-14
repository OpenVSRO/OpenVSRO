#pragma once

#include <windows.h>
#include <map>
#include <string>

struct sSMCConfig
{
    char    szDivisionIP[260];
    WORD    wDivisionPort;
    BOOL    bApplyAutoStartService;
    std::map<std::string, std::map<std::string, std::string> > mapSections;

    sSMCConfig();
    bool LoadFromFile(const char* pszPath = "ServiceManager.cfg");
};
