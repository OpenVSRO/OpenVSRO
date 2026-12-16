#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "ServerFramework/ServerApp.h"

// SR_GameServer: the game server of one shard. It runs the game world (CGame) for the players
// the shard manager sends here, takes the login steps from the shard manager and the agent
// servers (CMainProcess) and runs the database jobs on its overlap tasks.

// The application object (vftable 0xadce6c, g_GameServer 0xCC3880).
class CGameServer : public ServerFramework::CServerApp
{
public:
    // sub_401040 (the dynamic initializer of g_GameServer)
    CGameServer() {}
    // sub_4010A0 (scalar deleting destructor 0x4010f0)
    virtual ~CGameServer() {}                                               // 0

    // vf02 (0x401130): the game server's view (CDisplayWindow) in the server window.
    virtual bool OnWindowCreated();                                         // 2
    // vf07 (0x401710): exit log, SIGABRT handler, structured exceptions, then the main process
    // and the seven overlap tasks (the last five on CPUs 2..3); their tasks go into the main
    // process.
    virtual bool RegisterMainProcessTask();                                 // 7
    // vf11 (0x401b70): database, reference data, instance tables, the game; state 4 and the
    // endless loop checker.
    virtual bool OnLocalDataInitialized();                                  // 11
    // vf12 (0x401cd0): stops the endless loop checker and disconnects the database.
    virtual bool OnShutdown();                                              // 12
    // vf15 (0x401000): the game object dump of the factory.
    virtual void CustomDump();                                              // 15
    // vf16 (0x401020): reloads the quest scripts.
    virtual void OnFrameCommand();                                          // 16

public:
    // Former free functions (R4b, CGameServer placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CGameServer.
    // sub_4011C0: TRUE when a process (after the first of the snapshot) has an exe name that is a
    // part of strName.
    static bool IsProcessRunning(std::string strName);      // 0x4011C0
    // Func (0x4016d0): the _onexit handler: fatal log line, then an assertion
    // unless the server was shut down.
    static int __cdecl LogOnExit();                         // 0x4016D0
    static void __cdecl OnAbort(int);                       // 0x4016F0
    // sub_401390: the endless loop checker. Every second it compares the main process' loop tick
    // with the time; a loop that has not turned for 30 s is logged to EndlessLoopChecker.log and
    // asserted (a dump), then traced every 10 s; after the fourth trace it starts
    // userdump\userdump.exe on the process, waits until the dump tool is gone and exits.
    static DWORD WINAPI EndlessLoopCheckerThread(LPVOID pParam); // 0x401390
};

// The application instance (g_pServerApp).
extern CGameServer g_GameServer;

// 0xC66934: 1 while the endless loop checker runs (cleared by OnShutdown); 0xC825C0: its
// thread.
extern volatile LONG g_bGameServerWatchdogRun;
extern HANDLE g_hGameServerWatchdogThread;

// CShardManager::StartWatchdogThread (0x4016a0, the code of SR_ShardManager 0x40b4b0 with the
// game server's thread): the thread at priority -1.
BOOL GameServer_StartEndlessLoopChecker();
