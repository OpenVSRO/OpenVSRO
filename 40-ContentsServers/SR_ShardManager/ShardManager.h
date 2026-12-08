#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerFramework/ServerApp.h"

// SR_ShardManager: the manager of one shard. It keeps the accounts and characters of the shard's
// users, leads the login from the agent server to a game server, and owns the shard-wide state
// (guilds, alliances, parties, messenger, training camps, game worlds, siege fortresses,
// schedules) for the game servers of the shard.

// The application object.
class CShardManager : public ServerFramework::CServerApp
{
public:
    CShardManager() {}
    virtual ~CShardManager() {}                                             // 0

    // vf03 (0x40b5e0): the base configuration with security mode 3.
    virtual void SetDefaultEngineConfig();                                  // 3
    // vf07 (0x40b610): exit log, SIGABRT handler, structured exceptions, then the tasks:
    // main process, overlap jobs, shard maintainer, crest uploader, one-by-one processor and
    // the multi-farm billing checker (registered only; InitGameWorld starts it).
    virtual bool RegisterMainProcessTask();                                 // 7
    // vf11 (0x40b870): shard database, game worlds, managers, the main process' game world
    // initialisation, deleted characters, watchdog; state 4.
    virtual bool OnLocalDataInitialized();                                  // 11
    // vf12 (0x40b9b0): guild and training camp managers, database, watchdog.
    virtual bool OnShutdown();                                              // 12
    // vf17 (0x40b540): dwReserved 0 reloads the suspected user list.
    virtual void OnSuspectedUserCommand(DWORD dwReserved, DWORD dwCommand); // 17

public:
    // Former free functions (R4b, CShardManager placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CShardManager.
    // CShardManager::StartWatchdogThread (0x40b4b0): the thread at priority -1.
    static BOOL StartWatchdogThread();                      // 0x40B4B0
    // CShardManager_LogOnExit (0x40b5f0): the _onexit handler.
    static int __cdecl LogOnExit();                         // 0x40B5F0
    static void __cdecl OnAbort(int);                       // 0x40B600
    // 0x40B420: every 10 ms checks the main process' loop tick and asserts (at most every 10 s)
    // when the loop has not turned for more than 10 s.
    static DWORD WINAPI WatchdogThread(LPVOID pParam);      // 0x40B420
};

// The application instance (g_pServerApp).
extern CShardManager g_ShardManager;

// 0x846A3C: 1 while the watchdog runs (cleared by OnShutdown); 0x858898: its thread.
extern volatile LONG g_bShardWatchdogRun;
extern HANDLE g_hShardWatchdogThread;

