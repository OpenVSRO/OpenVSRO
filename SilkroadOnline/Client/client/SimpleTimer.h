#pragma once

// SimpleTimer.h: CSimpleTimer, the smoothed game clock of CGame (constructed by CGame's ctor
// 0x848BE0, Update called once per frame from CGame 0x8432D0). It keeps the last frame steps of
// about two seconds; a step that is neither below the average nor longer than the window is
// applied as the average plus 1/20 of the excess, the rest carried over (at most 200 ms). Obj
// SimpleTimer.cpp (0x62BD40..0x62C030; the other functions in the files.tsv range are
// SWorldMapDungeonData's and an ICF "return this + 4" getter). Method and member names ours.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LList

// CSimpleTimer (vftable 0xD9A2C0, 1 slot), size 0x2C.
class CSimpleTimer
{
public:
    // 0x62BE20: window 2000 ms, carry limit 200 ms, then Reset.
    CSimpleTimer();
    // 0x62BD70 (scalar deleting dtor 0x62BDC0): the list's destructor only.
    virtual ~CSimpleTimer();                                                    // 0

    // 0x62BD40: counters and steps cleared, both times set to timeGetTime. eax: the time (no
    // caller reads it), void here.
    void Reset();
    // 0x62BEC0 (attributed to CGame, its only caller): see the class comment. With a window of 0
    // the step list is emptied (dead: the window is always 2000). eax: the new m_dwTime, or a
    // list node on the window-0 path; void here.
    void Update();

public:
    DWORD               m_dwLastTime;   // +04 timeGetTime of the last Update
    DWORD               m_dwTime;       // +08 smoothed time: last raw time + the applied step
    DWORD               m_dwTotalTime;  // +0C sum of the applied steps
    LList<DWORD>::Type  m_listStep;     // +10 raw frame steps (ms) of the last window
    DWORD               m_dwCarry;      // +1C time not applied yet
    DWORD               m_dwWindow;     // +20 2000 ms
    DWORD               m_dwMaxCarry;   // +24 200 ms
    DWORD               m_dwStep;       // +28 the step applied by the last Update
};

C_ASSERT(FIELD_OFFSET(CSimpleTimer, m_listStep) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CSimpleTimer) == (sizeof(void*) == 8 ? 56 : 0x2C));
