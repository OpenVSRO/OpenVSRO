#include "ShardInfo.h"

sShardInfo::sShardInfo()
{
    nLocale = SHARD_LOCALE_NONE;
    bTeenage = 0;
    b05 = 0;
    bRequestPeriod = 0;
    bSiegeRunning = 0;
    bTaxPeriod = 0;
    // Only the first two SYSTEMTIMEs are cleared.
    ZeroMemory(&stPrevSiegeBegin, sizeof(stPrevSiegeBegin));
    ZeroMemory(&stSiegeBegin, sizeof(stSiegeBegin));
    byMeterRateFirstHour = 3;
    byMeterRateSecondHour = 5;
    bFlagEvent = FALSE;
    bBattleArenaRandom = 0;
    bBattleArenaParty = 0;
    bBattleArenaGuild = 0;
    bBattleArenaJob = 0;
    bArenaMatchOccupy = 0;
    bArenaMatchPoint = 0;
    bArenaMatchFlag = 0;
    wBattleArenaFlags = 0;
    bServerEventSystem = 0;
}

BYTE* MeterRateConfig_GetStatic()
{
    static BYTE s_abMeterRate[2] = { 0, 0 };
    return s_abMeterRate;
}
