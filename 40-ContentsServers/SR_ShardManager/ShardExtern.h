#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/Community/PartyInfo.h"
#include "ServerCommon/ShardDB.h"
#include "MainProcess.h"
#include "PackedDateTime.h"
#include "ShardDBQueries.h"

// The classes every SR_ShardManager group shares: the main process (CMainProcess,
// g_pMainProcess), the users (CUser, CCharacter, CClientManager), the shard DB and the packed
// local time.
