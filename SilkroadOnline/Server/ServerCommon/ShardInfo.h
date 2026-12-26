#pragma once

#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"

class CMsg;

// The shard configuration and the siege schedule state. SR_ShardManager fills it from its
// configuration and the siege schedule (CMainProcess + 0x42310) and sends it to every game
// server as 0x3C06 (sShardInfo::Write); SR_GameServer keeps the copy it receives
// (CMainProcess + 0x42400, sShardInfo::Read). The same source in both modules.

// Locales of the configuration (LOCALE key), sShardInfo::nLocale.
enum
{
    SHARD_LOCALE_NONE       = -1,
    SHARD_LOCALE_KOREA      = 0,
    SHARD_LOCALE_CHINA      = 1,
    SHARD_LOCALE_TAIWAN     = 2,
    SHARD_LOCALE_JAPAN      = 3,
    SHARD_LOCALE_VIETNAM    = 4,
    SHARD_LOCALE_ENGLISH    = 5,
};

// 0xAC bytes. SM_world's SHARD_SIEGE_SCHEDULE is a view of this structure (its +0x24.. fields).
struct sShardInfo
{
    // sShardInfo_ctor (SR_ShardManager 0x41bfd0, SR_GameServer 0x404e70)
    sShardInfo();
    // CMainProcess_ConfigStrings_dtor (SR_ShardManager 0x40c3a0, SR_GameServer 0x402700): the
    // two strings.
    ~sShardInfo() {}

#ifdef SR_GAMESERVER
    // sub_426410 (GameTime.cpp): one of the four battle arena kinds is on.
    BOOL IsBattleArenaEnabled() const;
    // sub_404880 (MainProcess.cpp): reads the 0x3C06 shard information (the fields in the
    // order of Write).
    void Read(CMsg* pMsg);
#endif
#ifdef SR_SHARDMANAGER
    // sShardInfo_Write (SR_ShardManager 0x41b7f0, SM_main2; ShardData.cpp): the 0x3C06 shard
    // information.
    void Write(CMsg* pMsg) const;
#endif

    int         nLocale;                // +00
    BYTE        bTeenage;               // +04 VIOLANCE_RESTRICT = TEENAGE
    BYTE        b05;                    // +05
    BYTE        ab06[2];                // +06
    std::string strCrestFtpUrl;         // +08 CREST_FTP_URL
    BYTE        bRequestPeriod;         // +24 siege request period running
    BYTE        bSiegeRunning;          // +25
    BYTE        bTaxPeriod;             // +26
    BYTE        b27;                    // +27
    SYSTEMTIME  stPrevSiegeBegin;       // +28
    SYSTEMTIME  stSiegeBegin;           // +38
    SYSTEMTIME  stSiegeEnd;             // +48
    SYSTEMTIME  stPeriodBegin;          // +58 the request or tax period that began last (at
                                        //     start: the next SCHEDULE_DEF_SIEGE_REQUEST_PERIOD)
    SYSTEMTIME  stPeriodEnd;            // +68
    std::string strBillingServerUrl;    // +78 BILLING_SERVER_URL
    BYTE        byMeterRateFirstHour;   // +94
    BYTE        byMeterRateSecondHour;  // +95
    BYTE        ab96[2];                // +96
    BOOL        bFlagEvent;             // +98
    BYTE        bBattleArenaRandom;     // +9C
    BYTE        bBattleArenaParty;      // +9D
    BYTE        bBattleArenaGuild;      // +9E
    BYTE        bBattleArenaJob;        // +9F
    BYTE        bArenaMatchOccupy;      // +A0
    BYTE        bArenaMatchPoint;       // +A1
    BYTE        bArenaMatchFlag;        // +A2
    BYTE        bA3;                    // +A3
    WORD        wBattleArenaFlags;      // +A4 bit 0 random, 1 party, 2 guild, 3 job
    BYTE        bServerEventSystem;     // +A6
    BYTE        bA7;                    // +A7
#ifdef SR_SHARDMANAGER
    // SR_ShardManager only: the game server's copy ends at +A8 (RTC_CMainProcess 0xADEBEC gives
    // the object size 0x424A8 = m_ShardInfo +42400 + 0xA8; its ctor 0x404e70 stops at +A6).
    DWORD       dwOsTimeChangeState;    // +A8 SR_ShardManager: 1 after its main process is built
#endif
};


// MeterRateConfig_GetStatic (SR_ShardManager 0x41b9b0, SR_GameServer 0x404820): the hours of
// the meter rate, {BYTE first hour, BYTE second hour}, a function-local static.
BYTE* MeterRateConfig_GetStatic();
