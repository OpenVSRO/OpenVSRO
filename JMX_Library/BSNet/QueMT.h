#pragma once

#include <windows.h>

#include <chrono>
#include <semaphore>

#include "BSLib/LockFreeQueue.h"
#include "BSLib/thread/SynchObject.h"

// Thread message queues; T is the element type (RTTI IQue<class CMsg *>). Pop returns FALSE only when the queue was stopped; on a timeout it
// returns TRUE with *pp == NULL.
template <class T>
class IQue
{
public:
    virtual ~IQue() {}

    virtual BOOL Close() = 0;
    virtual LONG GetSize() = 0;
    virtual BOOL IsEmpty() = 0;
    virtual BOOL IsFull() = 0;
    virtual BOOL Push(T p) = 0;
    virtual BOOL Pop(T* pp, DWORD dwTimeout, BOOL bEvenIfStopped) = 0;
    virtual BOOL Stop() = 0;
    virtual LONG Start() = 0;
    virtual void Reserved() = 0;
};

// The message queue of a task: any number of pushing and popping threads. Not in the original (fix):
// a lock-free queue and a semaphore instead of an I/O completion port with a critical section around
// each call. A waiting thread needs the system only when the queue was empty.
template <class T>
class CQueMT : public IQue<T>
{
public:
    CQueMT()
        : m_Ready(0), m_bActive(1)
    {
    }

    virtual ~CQueMT()
    {
        Close();
    }

    virtual BOOL Close()
    {
        return Stop();
    }

    virtual LONG GetSize()
    {
        return m_Items.GetSize();
    }

    virtual BOOL IsEmpty()
    {
        return m_Items.GetSize() == 0;
    }

    virtual BOOL IsFull()
    {
        return FALSE;
    }

    // FALSE when the queue is stopped.
    virtual BOOL Push(T p)
    {
        if (!m_bActive)
            return FALSE;
        m_Items.Push(p);
        m_Ready.release();
        return TRUE;
    }

    virtual BOOL Pop(T* pp, DWORD dwTimeout, BOOL bEvenIfStopped)
    {
        *pp = NULL;
        const DWORD dwStart = GetTickCount();
        for (;;)
        {
            if (!m_bActive && !bEvenIfStopped)
                return FALSE;

            if (dwTimeout == INFINITE)
            {
                m_Ready.acquire();
            }
            else
            {
                const DWORD dwPassed = GetTickCount() - dwStart;
                const DWORD dwRest = dwPassed < dwTimeout ? dwTimeout - dwPassed : 0;
                if (!(dwRest ? m_Ready.try_acquire_for(std::chrono::milliseconds(dwRest))
                             : m_Ready.try_acquire()))
                {
                    return TRUE;
                }
            }

            const BOOL bActive = m_bActive;
            if (bActive || bEvenIfStopped)
            {
                T p = NULL;
                if (m_Items.Pop(p))
                {
                    *pp = p;
                    return bActive;
                }
            }
            if (!bActive)
            {
                m_Ready.release();      // the wake-up of Stop goes on to the next waiting thread
                return FALSE;
            }
            // The wake-up of a Stop before Start: nothing to take.
        }
    }

    // Wakes every waiting thread; their Pop returns FALSE.
    virtual BOOL Stop()
    {
        if (InterlockedExchange(&m_bActive, 0))
            m_Ready.release();
        return TRUE;
    }

    virtual LONG Start()
    {
        return InterlockedExchange(&m_bActive, 1);
    }

    virtual void Reserved()
    {
    }

private:
    CLockFreeQueue<T>           m_Items;
    std::counting_semaphore<>   m_Ready;    // at least one per object in m_Items
    volatile LONG               m_bActive;
};
