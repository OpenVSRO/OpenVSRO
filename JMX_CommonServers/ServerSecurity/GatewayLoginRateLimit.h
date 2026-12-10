#pragma once

#include "FixedWindowRateLimiter.h"

inline bool ServerSecurity_GatewayLoginRateLimitAllows(
    CFixedWindowRateLimiter* pSessionLimiter, bool bSessionPolicyValid,
    bool bSessionPolicyEnabled, unsigned int dwSessionID, unsigned int dwSessionMaxPackets,
    unsigned int dwSessionWindowMs, CFixedWindowRateLimiter* pIPLimiter, bool bIPPolicyValid,
    bool bIPPolicyEnabled, bool bPeerAddressAvailable, unsigned int dwIP,
    unsigned int dwTick, unsigned int dwIPMaxPackets, unsigned int dwIPWindowMs,
    bool* pbCapacityExceeded)
{
    if (pbCapacityExceeded)
        *pbCapacityExceeded = false;
    if (!bSessionPolicyValid || !bIPPolicyValid)
        return false;
    if (bSessionPolicyEnabled
        && (!pSessionLimiter
            || !pSessionLimiter->Allow(dwSessionID, 0, dwTick, dwSessionMaxPackets,
                                       dwSessionWindowMs, pbCapacityExceeded)))
        return false;
    if (!bIPPolicyEnabled)
        return true;
    if (!bPeerAddressAvailable || !pIPLimiter)
        return false;
    return pIPLimiter->Allow(dwIP, 0, dwTick, dwIPMaxPackets, dwIPWindowMs,
                             pbCapacityExceeded);
}
