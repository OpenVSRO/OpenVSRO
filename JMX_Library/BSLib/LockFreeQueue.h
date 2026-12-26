#pragma once

#include <windows.h>

#include <atomic>
#include <deque>

#include "BSLib/BSAlloc.h"
#include "BSLib/thread/SynchObject.h"

// A first in, first out queue of pointers for any number of threads without a lock: a ring whose
// cells carry a sequence number (D. Vyukov's bounded queue). Not in the original, which takes a
// critical section for each message.
//
// The objects of one pushing thread come out in the order they went in, and so do those of two
// threads when one push ended before the other began. While the ring is full the objects go to a
// list with a lock, so Push never fails: a server that loads its data for minutes gets more messages
// than the ring holds.
template <class T>
class CLockFreeQueue
{
public:
    CLockFreeQueue()
        : m_nPush(0), m_nPop(0), m_nOverflow(0)
    {
        for (size_t i = 0; i < SIZE; ++i)
        {
            m_aCell[i].nSeq.store(i, std::memory_order_relaxed);
            m_aCell[i].value = NULL;
        }
    }

    void Push(T p)
    {
        // Once something is in the list, everything has to go there, or it would overtake.
        if (m_nOverflow.load(std::memory_order_acquire) == 0 && PushRing(p))
            return;
        CSingleLockBS lock(&m_csOverflow, TRUE);
        m_Overflow.push_back(p);
        m_nOverflow.fetch_add(1, std::memory_order_release);
    }

    // FALSE when the queue is empty. A push that has begun counts as an object: Pop waits for it.
    BOOL Pop(T& p)
    {
        if (PopRing(p))
            return TRUE;
        if (m_nOverflow.load(std::memory_order_acquire) == 0)
            return FALSE;
        CSingleLockBS lock(&m_csOverflow, TRUE);
        if (m_Overflow.empty())
            return FALSE;
        p = m_Overflow.front();
        m_Overflow.pop_front();
        m_nOverflow.fetch_sub(1, std::memory_order_release);
        return TRUE;
    }

    // Exact only while no other thread uses the queue.
    LONG GetSize() const
    {
        const size_t nPop = m_nPop.load(std::memory_order_acquire);
        const size_t nPush = m_nPush.load(std::memory_order_acquire);
        return (LONG)(nPush - nPop) + m_nOverflow.load(std::memory_order_acquire);
    }

private:
    enum { SIZE = 4096 };       // a power of two

    struct CELL
    {
        // i: free for push number i; i + 1: holds the object of push number i.
        std::atomic<size_t> nSeq;
        T                   value;
    };

    BOOL PushRing(T p)
    {
        size_t nPos = m_nPush.load(std::memory_order_relaxed);
        for (;;)
        {
            CELL& cell = m_aCell[nPos & (SIZE - 1)];
            const ptrdiff_t nDiff = (ptrdiff_t)(cell.nSeq.load(std::memory_order_acquire) - nPos);
            if (nDiff == 0)
            {
                if (m_nPush.compare_exchange_weak(nPos, nPos + 1, std::memory_order_relaxed))
                {
                    cell.value = p;
                    cell.nSeq.store(nPos + 1, std::memory_order_release);
                    return TRUE;
                }
            }
            else if (nDiff < 0)
            {
                return FALSE;       // full
            }
            else
            {
                nPos = m_nPush.load(std::memory_order_relaxed);
            }
        }
    }

    BOOL PopRing(T& p)
    {
        size_t nPos = m_nPop.load(std::memory_order_relaxed);
        for (int nSpin = 0;;)
        {
            CELL& cell = m_aCell[nPos & (SIZE - 1)];
            const ptrdiff_t nDiff = (ptrdiff_t)(cell.nSeq.load(std::memory_order_acquire) - (nPos + 1));
            if (nDiff == 0)
            {
                if (m_nPop.compare_exchange_weak(nPos, nPos + 1, std::memory_order_relaxed))
                {
                    p = cell.value;
                    cell.nSeq.store(nPos + SIZE, std::memory_order_release);
                    return TRUE;
                }
                continue;
            }
            if (nDiff < 0)
            {
                if (m_nPush.load(std::memory_order_acquire) == nPos)
                    return FALSE;   // empty
                // A push has the cell and is about to fill it.
                if (++nSpin < 64)
                    YieldProcessor();
                else
                    SwitchToThread();
            }
            nPos = m_nPop.load(std::memory_order_relaxed);
        }
    }

    // On cache lines of their own: pushing and popping threads do not slow each other down.
    BYTE                    m_abPad0[64];
    std::atomic<size_t>     m_nPush;
    BYTE                    m_abPad1[64];
    std::atomic<size_t>     m_nPop;
    BYTE                    m_abPad2[64];
    std::atomic<LONG>       m_nOverflow;    // objects in m_Overflow
    CELL                    m_aCell[SIZE];
    CCriticalSectionBS      m_csOverflow;
    std::deque<T, typename BSAlloc<T>::Type> m_Overflow;
};
