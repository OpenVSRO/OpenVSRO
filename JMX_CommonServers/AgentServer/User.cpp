#include "User.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"
#include "../ServerSecurity/FixedWindowRateLimiter.h"
#include "../ServerSecurity/OpcodeBlacklistPolicy.h"
#include "../ServerSecurity/PerIPConnectionLimit.h"
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerDataExtern.h"

CChunkAllocatorST<sUser> g_UserPool;
CUserManager g_UserManager;

namespace
{

struct AGENT_OPCODE_RATE_POLICY
{
    DWORD dwMaxPackets;
    DWORD dwWindowMs;
    BYTE byState;
};

enum
{
    AGENT_OPCODE_POLICY_UNCHECKED = 0,
    AGENT_OPCODE_POLICY_UNCONFIGURED,
    AGENT_OPCODE_POLICY_ENABLED,
    AGENT_OPCODE_POLICY_INVALID,
};

CFixedWindowRateLimiter g_OpcodeRateLimiter;
CFixedWindowRateLimiter g_LoginIPRateLimiter;
CFixedWindowRateLimiter g_ConnectionIPRateLimiter;
AGENT_OPCODE_RATE_POLICY g_aOpcodeRatePolicy[0x10000];
AGENT_OPCODE_BLACKLIST_STATE g_aOpcodeBlacklistState[0x10000];
AGENT_OPCODE_RATE_POLICY g_LoginIPRatePolicy = { 0, 0, AGENT_OPCODE_POLICY_UNCHECKED };
AGENT_OPCODE_RATE_POLICY g_ConnectionIPRatePolicy = { 0, 0, AGENT_OPCODE_POLICY_UNCHECKED };
AGENT_OPCODE_RATE_POLICY g_ConnectionsPerIPPolicy = { 0, 0, AGENT_OPCODE_POLICY_UNCHECKED };
CPerIPConnectionLimit g_AgentConnectionLimit;

AGENT_OPCODE_RATE_POLICY* GetOpcodeRatePolicy(WORD wOpcode)
{
    AGENT_OPCODE_RATE_POLICY* pPolicy = &g_aOpcodeRatePolicy[wOpcode];
    if (pPolicy->byState != AGENT_OPCODE_POLICY_UNCHECKED)
        return pPolicy;

    char szConfigKey[32];
    sprintf_s(szConfigKey, sizeof(szConfigKey), "opcode_rate_limit_%04x",
              (unsigned int)wOpcode);
    const char* pszValue = ServerConfig_FindExtraValue(szConfigKey);
    if (!pszValue)
    {
        pPolicy->byState = AGENT_OPCODE_POLICY_UNCONFIGURED;
        return pPolicy;
    }

    unsigned int dwMaxPackets;
    unsigned int dwWindowMs;
    if (!CFixedWindowRateLimiter::ParsePolicy(pszValue, &dwMaxPackets, &dwWindowMs))
    {
        pPolicy->byState = AGENT_OPCODE_POLICY_INVALID;
        LogPrintf(0x1000000,
                  "[OpcodeRateLimit] Invalid Server.cfg value for %s; expected "
                  "max_packets,window_ms",
                  szConfigKey);
        return pPolicy;
    }

    pPolicy->dwMaxPackets = dwMaxPackets;
    pPolicy->dwWindowMs = dwWindowMs;
    pPolicy->byState = AGENT_OPCODE_POLICY_ENABLED;
    return pPolicy;
}

AGENT_OPCODE_BLACKLIST_STATE GetOpcodeBlacklistPolicy(WORD wOpcode)
{
    AGENT_OPCODE_BLACKLIST_STATE& state = g_aOpcodeBlacklistState[wOpcode];
    if (state != AGENT_OPCODE_BLACKLIST_UNCHECKED)
        return state;

    char szConfigKey[32];
    sprintf_s(szConfigKey, sizeof(szConfigKey), "opcode_blacklist_%04x",
              (unsigned int)wOpcode);
    state = AgentSecurity_ParseOpcodeBlacklistPolicy(ServerConfig_FindExtraValue(szConfigKey));
    if (state == AGENT_OPCODE_BLACKLIST_INVALID)
        LogPrintf(0x2000001,
                  "[SecurityConfig] Invalid Server.cfg value for %s; expected 0 or 1; "
                  "opcode is blocked",
                  szConfigKey);
    return state;
}

AGENT_OPCODE_RATE_POLICY* GetLoginIPRatePolicy()
{
    if (g_LoginIPRatePolicy.byState != AGENT_OPCODE_POLICY_UNCHECKED)
        return &g_LoginIPRatePolicy;

    const char* pszValue = ServerConfig_FindExtraValue("agent_login_rate_limit_per_ip");
    if (!pszValue)
    {
        g_LoginIPRatePolicy.byState = AGENT_OPCODE_POLICY_UNCONFIGURED;
        return &g_LoginIPRatePolicy;
    }

    unsigned int dwMaxPackets;
    unsigned int dwWindowMs;
    if (!CFixedWindowRateLimiter::ParsePolicy(pszValue, &dwMaxPackets, &dwWindowMs))
    {
        g_LoginIPRatePolicy.byState = AGENT_OPCODE_POLICY_INVALID;
        LogPrintf(0x2000001,
                  "[SecurityConfig] Invalid agent_login_rate_limit_per_ip; expected "
                  "max_packets,window_ms");
        return &g_LoginIPRatePolicy;
    }

    g_LoginIPRatePolicy.dwMaxPackets = dwMaxPackets;
    g_LoginIPRatePolicy.dwWindowMs = dwWindowMs;
    g_LoginIPRatePolicy.byState = AGENT_OPCODE_POLICY_ENABLED;
    return &g_LoginIPRatePolicy;
}

AGENT_OPCODE_RATE_POLICY* GetConnectionIPRatePolicy()
{
    if (g_ConnectionIPRatePolicy.byState != AGENT_OPCODE_POLICY_UNCHECKED)
        return &g_ConnectionIPRatePolicy;

    const char* pszValue = ServerConfig_FindExtraValue("agent_connection_rate_limit_per_ip");
    if (!pszValue)
    {
        g_ConnectionIPRatePolicy.byState = AGENT_OPCODE_POLICY_UNCONFIGURED;
        return &g_ConnectionIPRatePolicy;
    }

    unsigned int dwMaxPackets;
    unsigned int dwWindowMs;
    if (!CFixedWindowRateLimiter::ParsePolicy(pszValue, &dwMaxPackets, &dwWindowMs))
    {
        g_ConnectionIPRatePolicy.byState = AGENT_OPCODE_POLICY_INVALID;
        LogPrintf(0x2000001,
                  "[SecurityConfig] Invalid agent_connection_rate_limit_per_ip; expected "
                  "max_packets,window_ms");
        return &g_ConnectionIPRatePolicy;
    }
    g_ConnectionIPRatePolicy.dwMaxPackets = dwMaxPackets;
    g_ConnectionIPRatePolicy.dwWindowMs = dwWindowMs;
    g_ConnectionIPRatePolicy.byState = AGENT_OPCODE_POLICY_ENABLED;
    return &g_ConnectionIPRatePolicy;
}

AGENT_OPCODE_RATE_POLICY* GetConnectionsPerIPPolicy()
{
    if (g_ConnectionsPerIPPolicy.byState != AGENT_OPCODE_POLICY_UNCHECKED)
        return &g_ConnectionsPerIPPolicy;

    const char* pszValue = ServerConfig_FindExtraValue("agent_max_connections_per_ip");
    if (!pszValue)
    {
        g_ConnectionsPerIPPolicy.byState = AGENT_OPCODE_POLICY_UNCONFIGURED;
        return &g_ConnectionsPerIPPolicy;
    }

    char* pszEnd = NULL;
    errno = 0;
    unsigned long ulLimit = strtoul(pszValue, &pszEnd, 10);
    if (errno == ERANGE || pszEnd == pszValue || *pszEnd || !ulLimit
        || ulLimit > 0x7FFFFFFFUL)
    {
        g_ConnectionsPerIPPolicy.byState = AGENT_OPCODE_POLICY_INVALID;
        LogPrintf(0x2000001,
                  "[SecurityConfig] Invalid agent_max_connections_per_ip; expected a positive "
                  "integer");
        return &g_ConnectionsPerIPPolicy;
    }

    g_ConnectionsPerIPPolicy.dwMaxPackets = (DWORD)ulLimit;
    g_ConnectionsPerIPPolicy.byState = AGENT_OPCODE_POLICY_ENABLED;
    return &g_ConnectionsPerIPPolicy;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// sUser

void __stdcall sUser::Release()
{
    if (bInUse)
    {
        bInUse = 0;
        g_UserPool.Free(this);
    }
}

sUser* UserPool_Alloc()
{
    sUser* pUser = g_UserPool.Alloc();
    pUser->bInUse = 1;
    return pUser;
}

// ---------------------------------------------------------------------------------------------
// CUserManager

CUserManager::CUserManager()
{
    m_bTrafficFilter = FALSE;
    m_dwTrafficMaxPackets = 100;
    m_dwTrafficPeriod = 60000;
}

CUserManager::~CUserManager()
{
    if (m_mapUser.size())
        BSAssertFail();
}

bool CUserManager::Register(sUser* pUser)
{
    if (Find(pUser->dwSessionID))
    {
        LogPrintf(0x1000000, "user register duplicated : %d, %d", pUser->dwSessionID,
                  pUser->dwJID);
        return false;
    }
    m_mapUser.insert(AgentUserMap::value_type(pUser->dwSessionID, pUser));
    return true;
}

bool CUserManager::Unregister(DWORD dwSessionID)
{
    AgentUserMap::iterator it = m_mapUser.find(dwSessionID);
    if (it == m_mapUser.end())
        return false;
    sUser* pUser = it->second;
    m_mapUser.erase(it);
    AgentOpcodeRateLimit_RemoveSession(dwSessionID);
    pUser->Release();
    return true;
}

sUser* CUserManager::Find(DWORD dwSessionID)
{
    AgentUserMap::iterator it = m_mapUser.find(dwSessionID);
    if (it == m_mapUser.end())
        return NULL;
    return it->second;
}

sUser* CUserManager::FindByJID(DWORD dwJID)
{
    for (AgentUserMap::iterator it = m_mapUser.begin(); it != m_mapUser.end(); ++it)
    {
        sUser* pUser = it->second;
        if (pUser->dwJID == dwJID)
            return pUser;
    }
    return NULL;
}

void CUserManager::RemoveAll()
{
    for (AgentUserMap::iterator it = m_mapUser.begin(); it != m_mapUser.end(); ++it)
        it->second->Release();
    m_mapUser.clear();
    AgentOpcodeRateLimit_Reset();
    g_UserPool.FreeAllBlocks();
}

void CUserManager::LoadTrafficFilterConfig()
{
    m_dwTrafficMaxPackets = 100;
    m_dwTrafficPeriod = 60000;
    const char* pszValue = ServerConfig_FindExtraValue("traffic_filter_activity");
    if (pszValue
        && CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszValue,
                          lstrlenA(pszValue), "service_on", lstrlenA("service_on")) == CSTR_EQUAL)
    {
        LogPrintf(0x2000000, "****************************");
        LogPrintf(0x2000000, "Traffic Filter Turned On !!!");
        m_bTrafficFilter = TRUE;
        pszValue = ServerConfig_FindExtraValue("traffic_filter_packet_count");
        if (pszValue)
            m_dwTrafficMaxPackets = atol(pszValue);
        pszValue = ServerConfig_FindExtraValue("traffic_filter_check_perid");
        if (pszValue)
            m_dwTrafficPeriod = atol(pszValue);
        LogPrintf(0x2000000, "Traffic Filter Configuration [%u Packets / %u ms]",
                  m_dwTrafficMaxPackets, m_dwTrafficPeriod);
        LogPrintf(0x2000000, "*****************************");
        return;
    }
    LogPrintf(0x1000000, "*****************************");
    LogPrintf(0x1000000, "Traffic Filter Turned Off !!!");
    LogPrintf(0x1000000, "*****************************");
    m_bTrafficFilter = FALSE;
}

bool AgentOpcodeRateLimit_Allow(DWORD dwSessionID, WORD wOpcode, bool* pbCapacityExceeded)
{
    if (pbCapacityExceeded)
        *pbCapacityExceeded = false;
    AGENT_OPCODE_RATE_POLICY* pPolicy = GetOpcodeRatePolicy(wOpcode);
    if (pPolicy->byState == AGENT_OPCODE_POLICY_UNCONFIGURED)
        return true;
    if (pPolicy->byState == AGENT_OPCODE_POLICY_INVALID)
        return false;

    return g_OpcodeRateLimiter.Allow((unsigned int)dwSessionID, (unsigned short)wOpcode,
                                     (unsigned int)GetTickCount(),
                                     (unsigned int)pPolicy->dwMaxPackets,
                                     (unsigned int)pPolicy->dwWindowMs,
                                     pbCapacityExceeded);
}

bool AgentOpcodeBlacklist_IsBlocked(WORD wOpcode, bool* pbInvalidPolicy)
{
    AGENT_OPCODE_BLACKLIST_STATE state = GetOpcodeBlacklistPolicy(wOpcode);
    if (pbInvalidPolicy)
        *pbInvalidPolicy = state == AGENT_OPCODE_BLACKLIST_INVALID;
    return AgentSecurity_ShouldBlockOpcode(state);
}

void AgentOpcodeRateLimit_RemoveSession(DWORD dwSessionID)
{
    g_OpcodeRateLimiter.RemoveSession((unsigned int)dwSessionID);
}

void AgentOpcodeRateLimit_Reset()
{
    g_OpcodeRateLimiter.Clear();
    g_LoginIPRateLimiter.Clear();
    memset(g_aOpcodeRatePolicy, 0, sizeof(g_aOpcodeRatePolicy));
    memset(g_aOpcodeBlacklistState, 0, sizeof(g_aOpcodeBlacklistState));
    memset(&g_LoginIPRatePolicy, 0, sizeof(g_LoginIPRatePolicy));
}

bool AgentLoginIPRateLimit_Allow(DWORD dwIP, bool* pbCapacityExceeded)
{
    if (pbCapacityExceeded)
        *pbCapacityExceeded = false;
    AGENT_OPCODE_RATE_POLICY* pPolicy = GetLoginIPRatePolicy();
    if (pPolicy->byState == AGENT_OPCODE_POLICY_UNCONFIGURED)
        return true;
    if (pPolicy->byState == AGENT_OPCODE_POLICY_INVALID)
        return false;
    return g_LoginIPRateLimiter.Allow((unsigned int)dwIP, 0,
                                      (unsigned int)GetTickCount(),
                                      (unsigned int)pPolicy->dwMaxPackets,
                                      (unsigned int)pPolicy->dwWindowMs,
                                      pbCapacityExceeded);
}

void AgentConnectionProtection_Initialize()
{
    g_ConnectionIPRateLimiter.Clear();
    g_AgentConnectionLimit.Clear();
    memset(&g_ConnectionIPRatePolicy, 0, sizeof(g_ConnectionIPRatePolicy));
    memset(&g_ConnectionsPerIPPolicy, 0, sizeof(g_ConnectionsPerIPPolicy));
}

bool AgentConnectionProtection_OnSessionCreated(DWORD dwSessionID)
{
    AGENT_OPCODE_RATE_POLICY* pRatePolicy = GetConnectionIPRatePolicy();
    AGENT_OPCODE_RATE_POLICY* pLimitPolicy = GetConnectionsPerIPPolicy();
    if (pRatePolicy->byState == AGENT_OPCODE_POLICY_UNCONFIGURED
        && pLimitPolicy->byState == AGENT_OPCODE_POLICY_UNCONFIGURED)
        return true;
    if (pRatePolicy->byState == AGENT_OPCODE_POLICY_INVALID
        || pLimitPolicy->byState == AGENT_OPCODE_POLICY_INVALID)
        return false;

    DWORD dwIP = 0;
    if (!dwSessionID || g_pBSNet->GetSessionPeerAddress(dwSessionID, NULL, &dwIP, NULL) != 1
        || !dwIP)
    {
        LogPrintf(0x2000001,
                  "[ConnectionProtection] Cannot identify new Agent session %u; denying it",
                  dwSessionID);
        return false;
    }

    bool bCapacityExceeded = false;
    if (pRatePolicy->byState == AGENT_OPCODE_POLICY_ENABLED
        && !g_ConnectionIPRateLimiter.Allow(
            (unsigned int)dwIP, 0, (unsigned int)GetTickCount(),
            (unsigned int)pRatePolicy->dwMaxPackets, (unsigned int)pRatePolicy->dwWindowMs,
            &bCapacityExceeded))
    {
        LogPrintf(0x2000001,
                  "[ConnectionProtection] Agent IP %u denied (connection rate or state "
                  "capacity)",
                  dwIP);
        return false;
    }

    if (pLimitPolicy->byState != AGENT_OPCODE_POLICY_ENABLED)
        return true;

    if (!g_AgentConnectionLimit.Register((unsigned int)dwSessionID, (unsigned int)dwIP,
                                         (unsigned int)pLimitPolicy->dwMaxPackets,
                                         &bCapacityExceeded))
    {
        LogPrintf(0x2000001,
                  "[ConnectionProtection] Agent session %u/IP %u denied by concurrent limit "
                  "%u%s",
                  dwSessionID, dwIP, pLimitPolicy->dwMaxPackets,
                  bCapacityExceeded ? " (tracking capacity)" : "");
        return false;
    }

    return true;
}

void AgentConnectionProtection_OnSessionClosed(DWORD dwSessionID)
{
    g_AgentConnectionLimit.Remove((unsigned int)dwSessionID);
}

void AgentConnectionProtection_Reset()
{
    g_ConnectionIPRateLimiter.Clear();
    g_AgentConnectionLimit.Clear();
    memset(&g_ConnectionIPRatePolicy, 0, sizeof(g_ConnectionIPRatePolicy));
    memset(&g_ConnectionsPerIPPolicy, 0, sizeof(g_ConnectionsPerIPPolicy));
}

// The count is compared for equality only: the check runs when the m_dwTrafficMaxPackets-th
// packet arrives, and the count starts again when that took at least the period.
bool CUserManager::CheckTraffic(sUser* pUser)
{
    if (!m_bTrafficFilter || !pUser)
        return true;
    if (++pUser->dwRecvCount != m_dwTrafficMaxPackets)
        return true;
    if (m_dwTrafficPeriod <= GetTickCount() - pUser->dwRecvTick)
    {
        pUser->dwRecvCount = 0;
        pUser->dwRecvTick = GetTickCount();
        return true;
    }
    const BYTE* pbyIP = (const BYTE*)&pUser->dwIP;
    LogPrintf(0x2000001, "[TrafficFilter] %s (RecvCnt : %d, Tic : %d, IP : %d.%d.%d.%d)",
              pUser->strID.c_str(), pUser->dwRecvCount, GetTickCount() - pUser->dwRecvTick,
              pbyIP[0], pbyIP[1], pbyIP[2], pbyIP[3]);
    return false;
}
