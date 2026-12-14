#pragma once

#include <windows.h>
#include <deque>

#include "BSLib/BSAlloc.h"

// Pool of non-zero 32-bit ids. Free ids wait in a FIFO; the pool refills itself in steps of
// m_dwGrowBy fresh ids when it runs low. Id 0 is never handed out.
class CIDPool
{
public:
    CIDPool()
    {
        m_dwNextID = 1;
        m_dwGrowBy = 5000;
    }

    // Not virtual in the original (the vtable holds Grow only).
    ~CIDPool()
    {
    }

    // Queues the next m_dwGrowBy ids.
    virtual void Grow()
    {
        // Once the sequence wraps, only explicitly returned IDs are available.
        for (DWORD i = 0; i < m_dwGrowBy && m_dwNextID != 0; ++i)
        {
            m_deqFree.push_back(m_dwNextID);
            ++m_dwNextID;
        }
    }

    // Grows when the queue is empty or holds fewer than a fifth of the step.
    DWORD Alloc()
    {
        if (m_deqFree.size() == 0 ||
            (double)m_dwGrowBy * (double)0.2f > (double)m_deqFree.size())
        {
            Grow();
        }
        if (m_deqFree.empty())
            return 0;
        DWORD dwID = m_deqFree.front();
        m_deqFree.pop_front();
        return dwID;
    }

    void Free(DWORD dwID)
    {
        if (dwID)
            m_deqFree.push_back(dwID);
    }

public:
    DWORD             m_dwGrowBy;   // +4
    DWORD             m_dwNextID;   // +8
    std::deque<DWORD, BSAlloc<DWORD>::Type> m_deqFree;  // +12
};

C_ASSERT(sizeof(CIDPool) == (sizeof(void*) == 8 ? 56 : 32));
