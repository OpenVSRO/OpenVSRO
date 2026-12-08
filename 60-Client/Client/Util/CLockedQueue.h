#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LList

// CLockedQueue<T>: a FIFO queue guarded by its own critical section (no vtable, so no RTTI; the name
// is ours). sizeof 0x24 = CRITICAL_SECTION (0x18) + the 12-byte LList control block. Instantiations:
// T = MSG in CControler (+0x2C, the window-input queue: Push 0xBA6E50, Pop 0xBA71B0) and T = SLogEntry*
// in client.cpp (the debug-log queue 0x00EECD1C: Push 0x831FE0, Pop 0x832090). The thiscall bodies take
// the critical section as `this`.
template <typename T>
class CLockedQueue
{
public:
    // The list is constructed first, then the critical section is initialised (as in CControler's ctor).
    CLockedQueue()
    {
        InitializeCriticalSection(&m_cs);
    }

    // BUG(CL-1045): the original leaves a critical section it has just deleted.
    ~CLockedQueue()
    {
        EnterCriticalSection(&m_cs);
        DeleteCriticalSection(&m_cs);
        LeaveCriticalSection(&m_cs);
        // then the list destructor frees the nodes and the head
    }

    // 0xBA6E50 (T = MSG) / 0x831FE0 (T = SLogEntry*): append a copy of the element under the lock.
    void Push(const T& item)
    {
        EnterCriticalSection(&m_cs);
        m_list.push_back(item);
        LeaveCriticalSection(&m_cs);
    }

    // 0xBA71B0 (T = MSG, returned through the hidden result pointer) / 0x832090 (T = SLogEntry*):
    // remove the front element and return it, under the lock. The caller checks IsEmpty / GetCount
    // first (the checked list asserts on an empty front()).
    T Pop()
    {
        EnterCriticalSection(&m_cs);
        T item = m_list.front();
        m_list.pop_front();
        LeaveCriticalSection(&m_cs);
        return item;
    }

    // Inlined by the callers (out-of-line copy 0xBA6570 is unreferenced): no element queued.
    bool IsEmpty()
    {
        EnterCriticalSection(&m_cs);
        bool bEmpty = m_list.size() == 0;
        LeaveCriticalSection(&m_cs);
        return bEmpty;
    }

    // Inlined by the client.cpp log functions: the number of queued elements.
    size_t GetCount()
    {
        EnterCriticalSection(&m_cs);
        size_t nCount = m_list.size();
        LeaveCriticalSection(&m_cs);
        return nCount;
    }

    // Inlined in CControler::ClearEventQueue (0xBA67C0): drop every element under the lock.
    void Clear()
    {
        EnterCriticalSection(&m_cs);
        m_list.clear();
        LeaveCriticalSection(&m_cs);
    }

private:
    CRITICAL_SECTION      m_cs;     // +0x00
    typename LList<T>::Type m_list; // +0x18 (proxy, head, size)

    CLockedQueue(const CLockedQueue&);              // not defined
    CLockedQueue& operator=(const CLockedQueue&);   // not defined
};
