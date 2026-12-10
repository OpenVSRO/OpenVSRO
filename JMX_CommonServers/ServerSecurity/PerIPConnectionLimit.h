#pragma once

#include <map>
#include <stddef.h>
#include <utility>

class CPerIPConnectionLimit
{
public:
    enum
    {
        MAX_TRACKED_SESSIONS = 65536
    };

    bool Register(unsigned int dwSessionID, unsigned int dwIP, unsigned int dwLimit,
                  bool* pbCapacityExceeded = NULL)
    {
        if (pbCapacityExceeded)
            *pbCapacityExceeded = false;
        if (!dwSessionID || !dwIP || !dwLimit)
            return false;
        if (m_mapSessionIP.find(dwSessionID) != m_mapSessionIP.end())
            return false;
        if (m_mapSessionIP.size() >= MAX_TRACKED_SESSIONS)
        {
            if (pbCapacityExceeded)
                *pbCapacityExceeded = true;
            return false;
        }

        std::map<unsigned int, unsigned int>::iterator itCount = m_mapIPCount.find(dwIP);
        unsigned int dwCount = itCount == m_mapIPCount.end() ? 0 : itCount->second;
        if (dwCount >= dwLimit)
            return false;

        m_mapSessionIP.insert(std::make_pair(dwSessionID, dwIP));
        m_mapIPCount[dwIP] = dwCount + 1;
        return true;
    }

    void Remove(unsigned int dwSessionID)
    {
        std::map<unsigned int, unsigned int>::iterator itSession =
            m_mapSessionIP.find(dwSessionID);
        if (itSession == m_mapSessionIP.end())
            return;

        std::map<unsigned int, unsigned int>::iterator itCount =
            m_mapIPCount.find(itSession->second);
        if (itCount != m_mapIPCount.end())
        {
            if (itCount->second > 1)
                --itCount->second;
            else
                m_mapIPCount.erase(itCount);
        }
        m_mapSessionIP.erase(itSession);
    }

    void Clear()
    {
        m_mapSessionIP.clear();
        m_mapIPCount.clear();
    }

private:
    std::map<unsigned int, unsigned int> m_mapSessionIP;
    std::map<unsigned int, unsigned int> m_mapIPCount;
};
