#pragma once

#include <errno.h>
#include <map>
#include <stdlib.h>
#include <utility>

// Per-session/per-opcode fixed-window counters. The caller supplies GetTickCount()
// so the policy can be tested independently of the Windows networking runtime.
class CFixedWindowRateLimiter
{
public:
    enum
    {
        MAX_TRACKED_BUCKETS = 65536,
        CAPACITY_PRUNE_INTERVAL_MS = 1000
    };

    CFixedWindowRateLimiter()
        : m_bPrunedAtCapacity(false), m_dwLastCapacityPruneTick(0)
    {
    }

    static bool ParsePolicy(const char* pszValue, unsigned int* pdwMaxPackets,
                            unsigned int* pdwWindowMs)
    {
        if (!pszValue || !*pszValue || !pdwMaxPackets || !pdwWindowMs)
            return false;

        char* pszEnd = NULL;
        errno = 0;
        unsigned long ulMaxPackets = strtoul(pszValue, &pszEnd, 10);
        if (errno == ERANGE || pszEnd == pszValue || *pszEnd != ',')
            return false;

        const char* pszWindow = pszEnd + 1;
        errno = 0;
        unsigned long ulWindowMs = strtoul(pszWindow, &pszEnd, 10);
        if (errno == ERANGE || pszEnd == pszWindow || *pszEnd != '\0'
            || !ulMaxPackets || !ulWindowMs
            || ulMaxPackets > 0x7FFFFFFFUL || ulWindowMs > 0x7FFFFFFFUL)
            return false;

        *pdwMaxPackets = (unsigned int)ulMaxPackets;
        *pdwWindowMs = (unsigned int)ulWindowMs;
        return true;
    }

    bool Allow(unsigned int dwSessionID, unsigned short wOpcode, unsigned int dwTick,
               unsigned int dwMaxPackets, unsigned int dwWindowMs,
               bool* pbCapacityExceeded = NULL)
    {
        if (pbCapacityExceeded)
            *pbCapacityExceeded = false;
        if (!dwSessionID || !dwMaxPackets || !dwWindowMs)
            return false;

        const RateKey key(dwSessionID, wOpcode);
        RateMap::iterator it = m_mapRates.find(key);
        if (it == m_mapRates.end())
        {
            if (m_mapRates.size() >= MAX_TRACKED_BUCKETS
                && (!m_bPrunedAtCapacity
                    || dwTick - m_dwLastCapacityPruneTick >= CAPACITY_PRUNE_INTERVAL_MS))
            {
                m_bPrunedAtCapacity = true;
                m_dwLastCapacityPruneTick = dwTick;
                PruneExpired(dwTick);
            }
            if (m_mapRates.size() >= MAX_TRACKED_BUCKETS)
            {
                if (pbCapacityExceeded)
                    *pbCapacityExceeded = true;
                return false;
            }
            m_mapRates.insert(
                RateMap::value_type(key, RateBucket(dwTick, 1, dwWindowMs)));
            return true;
        }

        RateBucket& bucket = it->second;
        if (dwTick - bucket.dwWindowStart >= dwWindowMs)
        {
            bucket.dwWindowStart = dwTick;
            bucket.dwPacketCount = 1;
            bucket.dwWindowMs = dwWindowMs;
            return true;
        }

        if (bucket.dwPacketCount >= dwMaxPackets)
            return false;

        ++bucket.dwPacketCount;
        return true;
    }

    void RemoveSession(unsigned int dwSessionID)
    {
        RateMap::iterator it = m_mapRates.lower_bound(RateKey(dwSessionID, 0));
        while (it != m_mapRates.end() && it->first.first == dwSessionID)
        {
            m_mapRates.erase(it++);
        }
    }

    void Clear()
    {
        m_mapRates.clear();
        m_bPrunedAtCapacity = false;
        m_dwLastCapacityPruneTick = 0;
    }

private:
    struct RateBucket
    {
        RateBucket(unsigned int dwStart, unsigned int dwCount, unsigned int dwWindow)
            : dwWindowStart(dwStart), dwPacketCount(dwCount), dwWindowMs(dwWindow)
        {
        }

        unsigned int dwWindowStart;
        unsigned int dwPacketCount;
        unsigned int dwWindowMs;
    };

    typedef std::pair<unsigned int, unsigned int> RateKey;
    typedef std::map<RateKey, RateBucket> RateMap;

    void PruneExpired(unsigned int dwTick)
    {
        RateMap::iterator it = m_mapRates.begin();
        while (it != m_mapRates.end())
        {
            if (dwTick - it->second.dwWindowStart >= it->second.dwWindowMs)
                m_mapRates.erase(it++);
            else
                ++it;
        }
    }

    RateMap m_mapRates;
    bool m_bPrunedAtCapacity;
    unsigned int m_dwLastCapacityPruneTick;
};
