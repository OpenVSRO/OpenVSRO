#pragma once

#include "UnsignedConfig.h"

enum AGENT_OPCODE_BLACKLIST_STATE
{
    AGENT_OPCODE_BLACKLIST_UNCHECKED = 0,
    AGENT_OPCODE_BLACKLIST_UNCONFIGURED,
    AGENT_OPCODE_BLACKLIST_BLOCKED,
    AGENT_OPCODE_BLACKLIST_INVALID
};

inline AGENT_OPCODE_BLACKLIST_STATE
AgentSecurity_ParseOpcodeBlacklistPolicy(const char* pszValue)
{
    if (!pszValue)
        return AGENT_OPCODE_BLACKLIST_UNCONFIGURED;

    unsigned int dwBlocked = 0;
    if (!ServerSecurity_ParseUnsignedConfig(pszValue, 1, true, &dwBlocked))
        return AGENT_OPCODE_BLACKLIST_INVALID;
    return dwBlocked ? AGENT_OPCODE_BLACKLIST_BLOCKED : AGENT_OPCODE_BLACKLIST_UNCONFIGURED;
}

inline bool AgentSecurity_ShouldBlockOpcode(AGENT_OPCODE_BLACKLIST_STATE state)
{
    return state == AGENT_OPCODE_BLACKLIST_BLOCKED || state == AGENT_OPCODE_BLACKLIST_INVALID;
}
