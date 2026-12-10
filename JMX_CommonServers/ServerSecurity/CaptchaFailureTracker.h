#pragma once

#include <map>
#include <utility>

class CCaptchaFailureTracker
{
public:
    enum
    {
        MAX_TRACKED_IPS = 65536,
        CAPACITY_PRUNE_INTERVAL_MS = 1000
    };

    CCaptchaFailureTracker()
        : m_bCapacityExceeded(false), m_bPrunedAtCapacity(false), m_dwLastPruneTick(0)
    {
    }

    bool AddFailure(unsigned int dwIP, unsigned int dwTick, unsigned int dwTolerance,
                    unsigned int dwBlockDurationMs)
    {
        if (!dwTolerance)
            return false;

        PruneAtCapacity(dwTick, dwBlockDurationMs);
        EntryMap::iterator it = m_mapEntry.find(dwIP);
        if (it != m_mapEntry.end() && IsExpired(it->second, dwTick, dwBlockDurationMs))
        {
            m_mapEntry.erase(it);
            UpdateCapacityState();
            it = m_mapEntry.end();
        }

        if (it == m_mapEntry.end())
        {
            if (m_mapEntry.size() >= MAX_TRACKED_IPS)
            {
                m_bCapacityExceeded = true;
                return true;
            }
            Entry entry;
            entry.dwFailureCount = 1;
            entry.dwLastFailureTick = dwTick;
            entry.dwBlockStartTick = 0;
            entry.bRestrictionActive = entry.dwFailureCount > dwTolerance;
            if (entry.bRestrictionActive)
                entry.dwBlockStartTick = dwTick;
            m_mapEntry.insert(EntryMap::value_type(dwIP, entry));
            UpdateCapacityState();
            return false;
        }

        Entry& entry = it->second;
        if (entry.dwFailureCount != ~0U)
            ++entry.dwFailureCount;
        entry.dwLastFailureTick = dwTick;
        if (!entry.bRestrictionActive && entry.dwFailureCount > dwTolerance)
        {
            entry.bRestrictionActive = true;
            entry.dwBlockStartTick = dwTick;
        }
        return false;
    }

    bool IsBlocked(unsigned int dwIP, unsigned int dwTick, unsigned int dwTolerance,
                   unsigned int dwBlockDurationMs)
    {
        if (!dwTolerance)
            return false;

        PruneAtCapacity(dwTick, dwBlockDurationMs);
        EntryMap::iterator it = m_mapEntry.find(dwIP);
        if (it == m_mapEntry.end())
            return m_bCapacityExceeded;

        Entry& entry = it->second;
        if (entry.dwFailureCount <= dwTolerance)
        {
            if (dwBlockDurationMs
                && dwTick - entry.dwLastFailureTick >= dwBlockDurationMs)
            {
                m_mapEntry.erase(it);
                UpdateCapacityState();
            }
            return false;
        }

        if (!entry.bRestrictionActive)
        {
            entry.bRestrictionActive = true;
            entry.dwBlockStartTick = dwTick;
        }
        if (!dwBlockDurationMs)
            return true;
        if (dwTick - entry.dwBlockStartTick < dwBlockDurationMs)
            return true;

        m_mapEntry.erase(it);
        UpdateCapacityState();
        return false;
    }

    void Clear()
    {
        m_mapEntry.clear();
        m_bCapacityExceeded = false;
        m_bPrunedAtCapacity = false;
        m_dwLastPruneTick = 0;
    }

    unsigned int GetTrackedCount() const
    {
        return (unsigned int)m_mapEntry.size();
    }

    bool IsCapacityExceeded() const
    {
        return m_bCapacityExceeded;
    }

private:
    struct Entry
    {
        Entry()
            : dwFailureCount(0), dwLastFailureTick(0), dwBlockStartTick(0),
              bRestrictionActive(false)
        {
        }

        unsigned int dwFailureCount;
        unsigned int dwLastFailureTick;
        unsigned int dwBlockStartTick;
        bool bRestrictionActive;
    };

    typedef std::map<unsigned int, Entry> EntryMap;

    static bool IsExpired(const Entry& entry, unsigned int dwTick,
                         unsigned int dwBlockDurationMs)
    {
        if (!dwBlockDurationMs)
            return false;
        if (entry.dwFailureCount && entry.bRestrictionActive)
            return dwTick - entry.dwBlockStartTick >= dwBlockDurationMs;
        return dwTick - entry.dwLastFailureTick >= dwBlockDurationMs;
    }

    void PruneAtCapacity(unsigned int dwTick, unsigned int dwBlockDurationMs)
    {
        if (!dwBlockDurationMs
            || (m_mapEntry.size() < MAX_TRACKED_IPS && !m_bCapacityExceeded)
            || (m_bPrunedAtCapacity
                && dwTick - m_dwLastPruneTick < CAPACITY_PRUNE_INTERVAL_MS))
            return;

        m_bPrunedAtCapacity = true;
        m_dwLastPruneTick = dwTick;
        EntryMap::iterator it = m_mapEntry.begin();
        while (it != m_mapEntry.end())
        {
            if (IsExpired(it->second, dwTick, dwBlockDurationMs))
                m_mapEntry.erase(it++);
            else
                ++it;
        }
        UpdateCapacityState();
    }

    void UpdateCapacityState()
    {
        if (m_mapEntry.size() < MAX_TRACKED_IPS)
            m_bCapacityExceeded = false;
    }

    EntryMap m_mapEntry;
    bool m_bCapacityExceeded;
    bool m_bPrunedAtCapacity;
    unsigned int m_dwLastPruneTick;
};
