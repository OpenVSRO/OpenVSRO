#pragma once

#include <windows.h>
#include <stddef.h>         // offsetof
#include <string.h>         // memset
#include <time.h>           // __time32_t, struct tm, _localtime32_s

// SRentItemRecord: the rental terms of an item. One row of refrentitem.txt (data type 99 of
// CGlobalDataManager::LoadData: operator new(0x68)), filed by the item code name in the hash at
// +0x4B8, and the rental state of an item instance (CSOItem +0x168, read by CSOItem::ReadRentInfo
// 0x8BB130). Plain values (its destructor is the empty 0x8BA770). No vptr, name ours. Obj SOItem.cpp
// range (0x8BA750..0x8BAA40); SRentItemRecord.cpp holds the out-of-line members.
struct SRentItemRecord
{
    // dwFlags bits (refrentitem.txt column / the packet's rent type).
    enum
    {
        RENT_FLAG_PERIOD   = 0x01,     // tBegin .. tEnd
        RENT_FLAG_DURATION = 0x02,     // n64Duration counts down
    };
    // dwState values (UpdateState).
    enum
    {
        RENT_STATE_NOT_YET   = 0,      // before tBegin
        RENT_STATE_ACTIVE    = 1,
        RENT_STATE_EXPIRED   = 2,
        RENT_STATE_UNLIMITED = 3,      // no period / duration term applies (the default)
    };

    __int64     n64Duration;    // +00 RENT_FLAG_DURATION: the time left (table: seconds, column
                                //     minutes x 60; packet: milliseconds, seconds x 1000)
    WORD        wValue08;       // +08
    WORD        wValue0A;       // +0A
    DWORD       dwFlags;        // +0C RENT_FLAG_*
    DWORD       dwState;        // +10 RENT_STATE_* (3 by default)
    __time32_t  tBegin;         // +14
    __time32_t  tEnd;           // +18
    struct tm   tmBegin;        // +1C local time of tBegin
    struct tm   tmEnd;          // +40 local time of tEnd
    BYTE        bCountDown;     // +64 1: DecreaseDuration counts n64Duration down (the packet sets it)
    BYTE        abyPad65[3];    // +65

    // 0x8BA750
    SRentItemRecord()
        : n64Duration(0)
        , wValue08(0)
        , wValue0A(0)
        , dwFlags(0)
        , dwState(RENT_STATE_UNLIMITED)
    {
    }

    // The clear CSOItem::Reset (0x8BCBC0) inlines: everything zero, the state unlimited.
    void Clear()
    {
        wValue08 = 0;
        wValue0A = 0;
        dwState = RENT_STATE_UNLIMITED;
        dwFlags = 0;
        n64Duration = 0;
        tBegin = 0;
        tEnd = 0;
        bCountDown = 0;
        memset(&tmBegin, 0, sizeof(tmBegin));
        memset(&tmEnd, 0, sizeof(tmEnd));
    }

    // 0x8BA7E0
    void AddFlags(DWORD dwAdd)
    {
        dwFlags |= dwAdd;
    }
    // 0x8BA7F0
    void SetState(DWORD dwNewState)
    {
        dwState = dwNewState;
    }
    // 0x8BA800 / 0x8BA810
    void SetValue08(WORD wValue)
    {
        wValue08 = wValue;
    }
    void SetValue0A(WORD wValue)
    {
        wValue0A = wValue;
    }
    // 0x8BA820
    void SetDuration(__int64 n64Value)
    {
        n64Duration = n64Value;
    }
    // 0x8BA830: the period and its local times.
    void SetPeriod(__time32_t tBeginTime, __time32_t tEndTime)
    {
        tBegin = tBeginTime;
        tEnd = tEndTime;
        _localtime32_s(&tmBegin, &tBegin);
        _localtime32_s(&tmEnd, &tEnd);
    }
    // 0x8BA870
    void SetCountDown(BYTE bValue)
    {
        bCountDown = bValue;
    }

    // 0x8BA880 / 0x8BA890 / 0x8BA8A0 / 0x8BA8B0 / 0x8BA8C0 / 0x8BA8D0 / 0x8BA8E0 / 0x8BA8F0 /
    // 0x8BA900 / 0x8BA910 (inline getters)
    WORD                GetValue08() const      { return wValue08; }
    WORD                GetValue0A() const      { return wValue0A; }
    DWORD               GetFlags() const        { return dwFlags; }
    __int64             GetDuration() const     { return n64Duration; }
    const __time32_t*   GetBeginTime() const    { return &tBegin; }
    const __time32_t*   GetEndTime() const      { return &tEnd; }
    const struct tm*    GetBeginTm() const      { return &tmBegin; }
    const struct tm*    GetEndTm() const        { return &tmEnd; }
    DWORD               GetState() const        { return dwState; }
    BYTE                IsCountingDown() const  { return bCountDown; }

    // 0x8BA920: a running duration term (RENT_FLAG_DURATION and the state active).
    bool IsDurationRunning() const;
    // 0x8BA940: a running duration loses nElapsedMs while counting down (floored at 0). The time
    // left, -1 when no duration runs.
    __int64 DecreaseDuration(int nElapsedMs);
    // 0x8BA990: the state for the current server time (CGame::GetCurrentServerTimeT).
    void UpdateState();
    // 0x8BAA10: the same terms as other (the flags equal, no duration term, and the same period
    // when the flags are exactly RENT_FLAG_PERIOD).
    bool IsSameTerms(const SRentItemRecord& other) const;
};

C_ASSERT(offsetof(SRentItemRecord, dwFlags)    == 0x0C);
C_ASSERT(offsetof(SRentItemRecord, dwState)    == 0x10);
C_ASSERT(offsetof(SRentItemRecord, tBegin)     == 0x14);
C_ASSERT(offsetof(SRentItemRecord, tmBegin)    == 0x1C);
C_ASSERT(offsetof(SRentItemRecord, tmEnd)      == 0x40);
C_ASSERT(offsetof(SRentItemRecord, bCountDown) == 0x64);
C_ASSERT(sizeof(SRentItemRecord) == 0x68);
