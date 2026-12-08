#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/Community/GuildCommon.h"
#include "Guild.h"

// The siege authority of the guild members (the right of a member in the fortress war): set by
// the guild master through the game server (0x78F7 subtype 46), reset when the guild takes a
// fortress (CSiegeFortressMgr::OnMsg_385F). The game servers learn the changes through 0x38F5
// subtypes 46 and 47.

// Siege authorities (InstanceGuildMember::SiegeAuthority)
enum
{
    GUILD_SIEGE_AUTH_NONE       = 0,
    GUILD_SIEGE_AUTH_COMMANDER  = 1,    // one member
    GUILD_SIEGE_AUTH_DEPUTY     = 2,    // up to 4 members
    GUILD_SIEGE_AUTH_SOLDIER    = 0x20, // up to 10 members
};

// Results of CGuild::SetMemberSiegeAuthority besides GUILD_OK (1) and GUILD_ERR_FAILED (2).
enum
{
    GUILD_ERR_SIEGE_AUTH_NOT_MEMBER     = 3,        // unreachable, see SM-114
    GUILD_ERR_SIEGE_AUTH_COMMANDER      = 0x4C58,
    GUILD_ERR_SIEGE_AUTH_FULL           = 0x4C59,
    GUILD_ERR_SIEGE_AUTH_HAS_ONE        = 0x4C5A,
    GUILD_ERR_SIEGE_AUTH_HAS_NONE       = 0x4C5C,
};

// ---------------------------------------------------------------------------------------------
// The siege authority functions (free functions so the guild classes need no new members;
// CGuildManager::OnSetSiegeAuthority of Guild.h is in GuildSiegeAuthority.cpp)

