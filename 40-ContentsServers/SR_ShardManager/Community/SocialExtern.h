#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/Community/PartyInfo.h"
#include "SR_ShardManager/OverlappedJobMgr.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/Transaction.h"

// What the social classes of SR_ShardManager (guilds, messenger, party manager, training camps,
// votes) use from other subsystems. Only the members they call are declared; the owning groups
// define them (the tests link stand-ins). The guild code adds its own in GuildExtern.h; the
// declarations shared with the other groups are in ShardExtern.h.

class CUser;

// ---------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------


enum
{
    SHARD_TABLE_FRIEND  = 0x14,
    SHARD_TABLE_MEMO    = 0x15,
    // 0x16 / 0x17 / 0x19: the training camp slots (ServerCommon\Community\TrainingCampCommon.h).
};
