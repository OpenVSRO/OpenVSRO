#include "PoolObject.h"

#include "ServerFramework/ServerDataExtern.h"

// The same code in SR_ShardManager (Messenger.cpp) and SR_GameServer (_QuickSlotData::vf00
// 0x407890).
void PoolObject_LogDoubleRelease(const char* pszName)
{
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", pszName);
    BSAssertFail();
}
