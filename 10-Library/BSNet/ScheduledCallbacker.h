#pragma once

#include <windows.h>
#include <vector>

#include "BSLib/BSAlloc.h"
#include "BSLib/BSDebug.h"

// Member callbacks of T that run every period of accumulated elapsed time, RTTI
// CScheduledCallbacker<class T, TTime>: unsigned long milliseconds for the maintainers and the main
// processes (CMaintainer, CShardMaintainer, CMainProcess, CGame, CGEventDaemon), float seconds for
// the game objects and the AI (CGObjChar, CGameAI). An entry is 16 bytes when T has single
// inheritance (CMaintainer, 4-byte member pointer) and 24 bytes otherwise: the 8-byte member
// pointer (function and this adjustment) is 8-byte aligned, +0C stays padding.
template <class T, class TTime>
class CScheduledCallbacker
{
public:
    typedef void (T::*PFN_CALLBACK)();

    struct SCHEDULE
    {
        TTime           tElapsed;       // +0
        TTime           tPeriod;        // +4
        T*              pObject;        // +8
        PFN_CALLBACK    pfnCallback;    // +C, +10 for an 8-byte member pointer
    };

    CScheduledCallbacker() {}
    virtual ~CScheduledCallbacker() {}                  // 0

    // Appends an entry, the period unchecked (CMaintainer::Initialize, the inlined push_back of
    // CShardMaintainer::LoadDeletedChars, the timer table of CGame::Initialize).
    void Add(TTime tPeriod, T* pObject, PFN_CALLBACK pfnCallback)
    {
        SCHEDULE s;
        s.tElapsed = 0;
        s.tPeriod = tPeriod;
        s.pObject = pObject;
        s.pfnCallback = pfnCallback;
        m_vecSchedules.push_back(s);
    }

    // The out-of-line register (SR_GameServer 0x612720 CGEventDaemon, sub_41BF50 CGame,
    // sub_4AB640 CGObjChar): a period of 0 or less asserts and the entry is added anyway.
    void Register(TTime tPeriod, T* pObject, PFN_CALLBACK pfnCallback)
    {
        if (tPeriod <= 0)
            BSAssertFail();
        SCHEDULE s;
        s.tElapsed = 0;
        s.tPeriod = tPeriod;
        s.pObject = pObject;
        s.pfnCallback = pfnCallback;
        m_vecSchedules.push_back(s);
    }

    // Adds the elapsed time to every entry and runs the ones that reached their period (once per
    // call, the remainder is kept). Nothing for no elapsed time. The August 2011 framework reads
    // the entries with vector::at (SR_ShardManager 0x432610, SR_GameServer 0x41BFA0 / 0x4AB690).
    void Tick(TTime tElapsed)
    {
        if (tElapsed == 0)
            return;
        for (size_t i = 0; i < m_vecSchedules.size(); ++i)
        {
#ifdef JMX_FRAMEWORK_2011_08
            SCHEDULE& s = m_vecSchedules.at(i);
#else
            SCHEDULE& s = m_vecSchedules[i];
#endif
            s.tElapsed += tElapsed;
            if (s.tElapsed >= s.tPeriod)
            {
                s.tElapsed -= s.tPeriod;
                (s.pObject->*s.pfnCallback)();
            }
        }
    }

    // sub_4AB600: every entry is dropped.
    void Clear()
    {
        m_vecSchedules.erase(m_vecSchedules.begin(), m_vecSchedules.end());
    }

public:
    std::vector<SCHEDULE, typename BSAlloc<SCHEDULE>::Type> m_vecSchedules;  // +4
};
