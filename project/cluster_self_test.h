#pragma once
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerConfig.h"
#include "project/game_server_paths.h"
#include "project/machine_instance.h"

inline bool RunClusterSelfTest()
{
    SERVER_BODY* oldSelf = g_pSelfBody;
    ServerBodyList* oldList = g_pServerBodyList;
    SERVER_BODY parent = {};
    SERVER_BODY bodies[8] = {};
    CERT_MODULE module = {};
    CERT_MACHINE machine = {};
    strcpy_s(module.szName, sizeof(module.szName), "SR_GameServer");
    strcpy_s(machine.szPublicIP, sizeof(machine.szPublicIP), "127.0.0.1");
    parent.wID = 6;
    ServerBodyList list;
    list.push_back(&parent);
    for (int i = 0; i < 8; ++i)
    {
        bodies[i].wID = static_cast<WORD>(9 + i);
        bodies[i].wParentID = 6;
        bodies[i].wPort = static_cast<WORD>(6422 + i);
        bodies[i].pModule = &module;
        bodies[i].pMachine = &machine;
        list.push_back(&bodies[i]);
    }
    g_pSelfBody = &parent;
    g_pServerBodyList = &list;
    bool ok = ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.1") == NULL;
    for (int i = 0; i < 8; ++i)
        ok = ok && ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.1", static_cast<WORD>(6422 + i)) == &bodies[i];
    ok = ok && !ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.1", 6400);
    ok = ok && !ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.2", 6422);
    bodies[1].wPort = 6422;
    ok = ok && !ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.1", 6422);
    list.clear(); list.push_back(&parent); list.push_back(&bodies[0]);
    ok = ok && ServerBody_FindChildByModuleAndAddr("SR_GameServer", "127.0.0.1") == &bodies[0];
    g_pSelfBody = oldSelf;
    g_pServerBodyList = oldList;

    const std::map<std::string, std::string> oldOptions = g_ServerGlobals.mapExtra;
    g_pSelfBody = &parent;
    parent.dwMachineID = 2;
    bodies[0].dwMachineID = 2;
    g_ServerGlobals.mapExtra.clear();
    g_ServerGlobals.mapExtra["GameServerCount"] = "2";
    g_ServerGlobals.mapExtra["GameServer1_Port"] = "6422";
    g_ServerGlobals.mapExtra["GameServer1_Path"] = "C:\\cluster\\GS1";
    g_ServerGlobals.mapExtra["GameServer2_Port"] = "6423";
    g_ServerGlobals.mapExtra["GameServer2_Path"] = "C:\\cluster\\GS2";
    std::string executable;
    ok = ok && MachineInstancePath(&bodies[0], &executable) && executable == "C:\\cluster\\GS1\\SR_GameServer.exe";
    bodies[0].wPort = 6423;
    ok = ok && MachineInstancePath(&bodies[0], &executable) && executable == "C:\\cluster\\GS2\\SR_GameServer.exe";
    g_ServerGlobals.mapExtra["GameServer1_Port"] = "6423";
    ok = ok && !MachineInstancePath(&bodies[0], &executable);
    g_ServerGlobals.mapExtra["GameServerCount"] = "2junk";
    ok = ok && !MachineInstancePath(&bodies[0], &executable);
    strcpy_s(module.szName, sizeof(module.szName), "AgentServer");
    g_ServerGlobals.mapExtra.clear();
    g_ServerGlobals.mapExtra["AgentServerCount"] = "8";
    for (int i = 1; i <= 8; ++i)
    {
        char key[48], value[MAX_PATH];
        sprintf_s(key, sizeof(key), "AgentServer%d_Port", i);
        sprintf_s(value, sizeof(value), "%d", 4731+i);
        g_ServerGlobals.mapExtra[key] = value;
        sprintf_s(key, sizeof(key), "AgentServer%d_Path", i);
        sprintf_s(value, sizeof(value), "C:\\cluster\\AG%d", i);
        g_ServerGlobals.mapExtra[key] = value;
    }
    for (int i = 1; i <= 8; ++i)
    {
        bodies[0].wPort = static_cast<WORD>(4731+i);
        char expected[MAX_PATH];
        sprintf_s(expected, sizeof(expected), "C:\\cluster\\AG%d\\AgentServer.exe", i);
        ok = ok && MachineInstancePath(&bodies[0], &executable) && executable == expected;
    }
    bodies[0].wPort = 4740;
    ok = ok && !MachineInstancePath(&bodies[0], &executable);
    g_pSelfBody = oldSelf;
    char oldDirectory[MAX_PATH];
    strcpy_s(oldDirectory, sizeof(oldDirectory), g_ServerGlobals.szModuleDir);
    WORD port = 0;
    g_ServerGlobals.mapExtra.clear();
    ok = ok && ServerConfig_ReadMyPort(&port) && !port;
    g_ServerGlobals.mapExtra["MyPort"] = "6422";
    ok = ok && ServerConfig_ReadMyPort(&port) && port == 6422;
    const char* invalid[] = { "0", "65536", "-1", "bad", "6422junk", "" };
    for (size_t i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i)
    {
        g_ServerGlobals.mapExtra["MyPort"] = invalid[i];
        ok = ok && !ServerConfig_ReadMyPort(&port);
    }
    strcpy_s(g_ServerGlobals.szModuleDir, MAX_PATH, "C:\\cluster\\GS1");
    g_ServerGlobals.mapExtra["MapDataPath"] = "..\\Shared";
    ok = ok && GameServerConfiguredRoot("MapDataPath") == "C:\\cluster\\Shared\\";
    g_ServerGlobals.mapExtra = oldOptions;
    strcpy_s(g_ServerGlobals.szModuleDir, MAX_PATH, oldDirectory);
    return ok;
}
