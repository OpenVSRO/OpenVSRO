#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

// CLineUpper<float, unsigned long> (the RTTI name; TKey float, TValue DWORD), a 1-based binary
// min-heap of (key, value) pairs. The AI uses
// one on the stack to line up the monsters around a tactics by their distance (value = game
// ID) and takes the nearest ones first. Slot 0 of the vector is a dummy entry; m_nCount entries
// follow it. Entries beyond m_nCount stay in the vector and are reused by the next Push.

template <class TKey, class TValue>
class CLineUpper
{
public:
    struct ENTRY
    {
        TKey    fKey;           // +0
        TValue  dwValue;        // +4
    };

    // sub_542A00 (__stdcall): an empty vector (no dummy entry yet; Reset adds it). The count is
    // left as the memory held.
    CLineUpper()
    {
    }
    // CLineUpper::dtor (0x542A50, deleting CLineUpper::vf00 0x542EC0): frees the vector.
    virtual ~CLineUpper()                                                    // 0
    {
    }

    // sub_542AC0 (in eax): no entries; the vector holds only the dummy entry (0, 0).
    void Reset();
    // sub_542B10 (value in edi, heap in esi, key pushed): the pair becomes entry m_nCount + 1
    // (overwritten when the vector is long enough, appended otherwise); always 1. The caller
    // restores the order with SiftUp.
    BOOL Push(TValue dwValue, TKey fKey);
    // sub_542B90 (__fastcall, heap in edx, index pushed): moves the entry up while its parent
    // has a key that is not smaller.
    void SiftUp(DWORD dwIndex);
    // sub_542C90 (__thiscall): the value of the smallest key, 0 when empty; the last entry
    // takes its place and moves down.
    TValue Pop();

public:
    int                 m_nCount;           // +04 the entries after the dummy
    std::vector<ENTRY>  m_vecHeap;          // +08
};

C_ASSERT(sizeof(CLineUpper<float, DWORD>::ENTRY) == 8);
C_ASSERT(sizeof(CLineUpper<float, DWORD>) == 0x18);
