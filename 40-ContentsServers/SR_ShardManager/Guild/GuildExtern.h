#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "BSLib/DB/Database.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_ShardManager/Community/SocialExtern.h"

// The parts of other SR_ShardManager groups that the guild, alliance and crest uploader code
// (SM_social1) calls, on top of the shared ones of SocialExtern.h. Only declarations; the owning
// groups supply the real classes (with these members at the offsets given) and the definitions.

// ---------------------------------------------------------------------------------------------
// The guild tables of the shard DB (CShardDB::GetTable).
enum
{
    SHARD_DB_TABLE_GUILD            = 0x0B,
    SHARD_DB_TABLE_GUILDMEMBER      = 0x0C,
    SHARD_DB_TABLE_ALLIEDCLANS      = 0x0D,
    SHARD_DB_TABLE_GUILDWAR         = 0x0E,
    SHARD_DB_TABLE_GPHISTORY        = 0x0F,
};

// ---------------------------------------------------------------------------------------------
