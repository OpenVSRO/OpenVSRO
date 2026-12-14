#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString / LWString
#include "STimeCheck.h"

struct SGWndRuntimeClass;

// SClientSettings: the client settings of CGame (embedded at CGame+0x6F8, global 0x00EED578; the
// inlined accessor 0x4F9CA0 returns its address). No RTTI; name ours. 0x1F0 bytes (CGame's string
// checker pointer follows at +0x8E8). Constructor 0x503360, destructor 0x838B80 (the member
// destructors only: the strings in reverse order, STimeCheck's empty one). The start-up option
// loader (CGame 0x8469C0) and the pack-file opener (CGame 0x83A7A0) fill most of it; only the fields
// with ported readers or writers are named.
struct SClientSettings
{
    // 0x503360
    SClientSettings();

    DWORD                dw000;                   // +0x000 .. +0x00C untouched by the constructor
    DWORD                dw004;
    DWORD                dw008;
    DWORD                dw00C;
    LWString             strAccountId;            // +0x010 the account name CPSTitle puts into the login form (control 41)
    DWORD                dwSelectedShardId;       // +0x02C 0; shard of the last login request (CPSTitle::RequestLogin)
    LWString             strRecentServer;         // +0x030 the selected / most recent server name (registry RECENTSERVER)
    LString              strGatewayAddress;       // +0x04C the gateway of the chosen division / gateway
                                                  //        (divisioninfo.txt; CGame::LoadStartupOptions)
    LString              strGameName;             // +0x068 type.txt GameType: "Silkroad" / "Silkroad_TestIn" /
                                                  //        "Silkroad_TestExt"
    int                  nGameType;               // +0x084 -1; 0 / 1 / 2 for those game types
    LString              strRegistryKey;          // +0x088 "Software\\Joymax\\" + strGameName
    LString              strMediaPath;            // +0x0A4 the data root ("%stextdata\\..." prefix): "server_dep\\"
                                                  //        + the mode's game name + "\\", lower case
    LString              strGraphicDriverDate;    // +0x0C0 appended to the crash report after "Graphic Driver Date : "
    SYSTEMTIME           stGraphicDriverDate;     // +0x0DC last write time (local) of the display driver file
                                                  //        (ReadGraphicDriverDate 0x83B1E0); a year below 2004
                                                  //        (and nonzero): the old-driver warning dialog
    BYTE                 bCheckGraphicDriver;     // +0x0EC 1: CGame::Initialize checks the driver date; the
                                                  //        warning dialog's check box clears it (Setting\Exception.dat)
    BYTE                 byReserved0ED;           // +0x0ED
    WORD                 wGatewayPort;            // +0x0EE gateport.txt of Media.pk2 (when present)
    DWORD                dwClientVersion;         // +0x0F0 the title screen shows "Ver %d.%03d" of (value + 1000);
                                                  //        its last decimal digit starts the crash dump file name;
                                                  //        sv.t of Media.pk2 (CGame::LoadStartupOptions)
    DWORD                dw0F4;                   // +0x0F4
    STimeCheck           timeCheck;               // +0x0F8 armed with 30 by CGame's start-up
    DWORD                dw114;                   // +0x114
    DWORD                dwValue118;              // +0x118 crash dump file name and the first SilkErrSender argument;
                                                  //        the first number of the command line ("/m d g"; only
                                                  //        while 0): 1 TestIn, 6 TestExt media path; a CPSMission
                                                  //        start process sets 1
    DWORD                nDivisionIndex;          // +0x11C the second number of the command line: divisioninfo.txt
    DWORD                nGatewayIndex;           // +0x120 the third: the gateway of that division
    SGWndRuntimeClass*   pStartProcessClass;      // +0x124 the first process (CGame::InitializeGame queues it)
    BYTE                 bForceWindowed;          // +0x128 windowed layout regardless of SGameOptions::bWindowed
                                                  //        (set when the start process is CPSMission)
    BYTE                 byLoginOption129;        // +0x129 1; CPSTitle::RequestLogin: 0 for a "#$T" tagged server, else 1
    BYTE                 bTaggedServerLogin;      // +0x12A the chosen server carried the "#$T" tag (language 0 only)
    BYTE                 bShardSelected;          // +0x12B 1; RequestLogin found the server name in the list
    BYTE                 by12C;                   // +0x12C 1
    BYTE                 byLoginOption12D;        // +0x12D 1; as +0x129
    BYTE                 byLoginOption12E;        // +0x12E 1; as +0x129
    BYTE                 bLodDebug;               // +0x12F with bLodDebugTarget: log the selected object's LOD change
    BYTE                 bLodDebugTarget;         // +0x130
    BYTE                 abReserved131[3];        // +0x131
    float                fLodHeightFactor;        // +0x134 LOD scale = factor * scaled height + bias (-0.09)
    float                fLodHeightBias;          // +0x138 (1.3)
    LString              strDebugText;            // +0x13C last debug line (the LOD log target)
    DWORD                dwStartCharacter;        // +0x158 1 (CGame's constructor); option.txt StartCharacter
    DWORD                dwStartWeapon;           // +0x15C 62 (CGame's constructor); option.txt StartWeapon
    DWORD                dwLanguage;              // +0x160 text-table language column / CStringCheck language;
                                                  //        WinMain sets 5; the second SilkErrSender argument;
                                                  //        1 shows the pre-logo (CPSLogo); CPSTitle tests 1 / 3 / 5
                                                  //        and 0 (connection mode, server list status texts)
    LString              strGameGuard;            // +0x164 type.txt GameGuard
    LString              strMarkFtpAddr;          // +0x180 type.txt MarkFTPAddr
    LString              strMarkFtpPath;          // +0x19C type.txt MarkFTPPath
    LString              strIntroName;            // +0x1B8 option.txt IntroName (the intro camera script)
    LString              strTitleMusic;           // +0x1D4 the looping sound of the title screen (option.txt IntroBGM)
};
C_ASSERT(sizeof(SClientSettings) == (sizeof(void*) == 8 ? 568 : 0x1F0));
C_ASSERT(offsetof(SClientSettings, strAccountId)         == 0x010);
C_ASSERT(offsetof(SClientSettings, dwSelectedShardId) == (sizeof(void*) == 8 ? 48 : 0x02C));
C_ASSERT(offsetof(SClientSettings, strRecentServer) == (sizeof(void*) == 8 ? 56 : 0x030));
C_ASSERT(offsetof(SClientSettings, strGatewayAddress) == (sizeof(void*) == 8 ? 88 : 0x04C));
C_ASSERT(offsetof(SClientSettings, strGameName) == (sizeof(void*) == 8 ? 120 : 0x068));
C_ASSERT(offsetof(SClientSettings, nGameType) == (sizeof(void*) == 8 ? 152 : 0x084));
C_ASSERT(offsetof(SClientSettings, strRegistryKey) == (sizeof(void*) == 8 ? 160 : 0x088));
C_ASSERT(offsetof(SClientSettings, strMediaPath) == (sizeof(void*) == 8 ? 192 : 0x0A4));
C_ASSERT(offsetof(SClientSettings, strGraphicDriverDate) == (sizeof(void*) == 8 ? 224 : 0x0C0));
C_ASSERT(offsetof(SClientSettings, stGraphicDriverDate) == (sizeof(void*) == 8 ? 256 : 0x0DC));
C_ASSERT(offsetof(SClientSettings, bCheckGraphicDriver) == (sizeof(void*) == 8 ? 272 : 0x0EC));
C_ASSERT(offsetof(SClientSettings, dwClientVersion) == (sizeof(void*) == 8 ? 276 : 0x0F0));
C_ASSERT(offsetof(SClientSettings, timeCheck) == (sizeof(void*) == 8 ? 284 : 0x0F8));
C_ASSERT(offsetof(SClientSettings, dwValue118) == (sizeof(void*) == 8 ? 316 : 0x118));
C_ASSERT(offsetof(SClientSettings, pStartProcessClass) == (sizeof(void*) == 8 ? 328 : 0x124));
C_ASSERT(offsetof(SClientSettings, bForceWindowed) == (sizeof(void*) == 8 ? 336 : 0x128));
C_ASSERT(offsetof(SClientSettings, byLoginOption129) == (sizeof(void*) == 8 ? 337 : 0x129));
C_ASSERT(offsetof(SClientSettings, bTaggedServerLogin) == (sizeof(void*) == 8 ? 338 : 0x12A));
C_ASSERT(offsetof(SClientSettings, bShardSelected) == (sizeof(void*) == 8 ? 339 : 0x12B));
C_ASSERT(offsetof(SClientSettings, byLoginOption12D) == (sizeof(void*) == 8 ? 341 : 0x12D));
C_ASSERT(offsetof(SClientSettings, byLoginOption12E) == (sizeof(void*) == 8 ? 342 : 0x12E));
C_ASSERT(offsetof(SClientSettings, bLodDebug) == (sizeof(void*) == 8 ? 343 : 0x12F));
C_ASSERT(offsetof(SClientSettings, bLodDebugTarget) == (sizeof(void*) == 8 ? 344 : 0x130));
C_ASSERT(offsetof(SClientSettings, fLodHeightFactor) == (sizeof(void*) == 8 ? 348 : 0x134));
C_ASSERT(offsetof(SClientSettings, fLodHeightBias) == (sizeof(void*) == 8 ? 352 : 0x138));
C_ASSERT(offsetof(SClientSettings, strDebugText) == (sizeof(void*) == 8 ? 360 : 0x13C));
C_ASSERT(offsetof(SClientSettings, dwStartCharacter) == (sizeof(void*) == 8 ? 392 : 0x158));
C_ASSERT(offsetof(SClientSettings, dwLanguage) == (sizeof(void*) == 8 ? 400 : 0x160));
C_ASSERT(offsetof(SClientSettings, strGameGuard) == (sizeof(void*) == 8 ? 408 : 0x164));
C_ASSERT(offsetof(SClientSettings, wGatewayPort) == (sizeof(void*) == 8 ? 274 : 0x0EE));
C_ASSERT(offsetof(SClientSettings, nDivisionIndex) == (sizeof(void*) == 8 ? 320 : 0x11C));
C_ASSERT(offsetof(SClientSettings, nGatewayIndex) == (sizeof(void*) == 8 ? 324 : 0x120));
C_ASSERT(offsetof(SClientSettings, dwStartWeapon) == (sizeof(void*) == 8 ? 396 : 0x15C));
C_ASSERT(offsetof(SClientSettings, strMarkFtpAddr) == (sizeof(void*) == 8 ? 440 : 0x180));
C_ASSERT(offsetof(SClientSettings, strMarkFtpPath) == (sizeof(void*) == 8 ? 472 : 0x19C));
C_ASSERT(offsetof(SClientSettings, strIntroName) == (sizeof(void*) == 8 ? 504 : 0x1B8));
C_ASSERT(offsetof(SClientSettings, strTitleMusic) == (sizeof(void*) == 8 ? 536 : 0x1D4));
