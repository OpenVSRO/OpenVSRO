#pragma once

// ETime.h: CETime (RTTI .?AVCETime@@, vftable 0xE09434: Reset, Update; no virtual destructor),
// the frame clock of gfxmainframe: frames per second, a frame rate limit, the elapsed time per
// frame (scaled, optionally smoothed) and the totals. Embedded by CGFXMainFrame (ctor 0xBA5A50),
// the edit controls CIFEdit / CNIFEdit (caret blink) and others. Obj ETime.cpp (0xBA99E0..
// 0xBA9F40, with CETimeHighPerformance and CTimeSleep; files.tsv puts the start in GObj.cpp).
// No symbols or strings: method and member names ours. The destructor is implicit (the owners
// inline the list destructor of the smoother).

#include <windows.h>

#include "FrameTimeSmoother.h"

// CETime, size 0x64.
class CETime
{
public:
    // 0xBA9CC0: speed 1.0, everything else 0 (no frame limit, no smoothing), then Reset.
    CETime();

    // 0xBA9AD0: clears the totals and starts the clock at timeGetTime. eax: the time (no caller
    // reads it); void here because CETimeHighPerformance::Reset leaves nothing in eax.
    virtual void Reset();                                                       // 0
    // 0xBA9E70: one frame. With a frame limit, FALSE (nothing changed) while less than one frame
    // interval has passed; else the clock advances by whole intervals (m_nSkippedFrames, at most
    // 20 counted). The elapsed time is the clock step times m_fSpeed (truncated), smoothed when
    // switched on. TRUE.
    virtual BOOL Update();                                                      // 1

    // 0xBA9AA0: frame limit in frames per second (0: none). eax: the interval (undefined for 0),
    // void here.
    void SetFrameRate(UINT nFrameRate);
    // 0xBA9B00 (no caller)
    void DisableSmoothing();
    // 0xBA9C80: switches the smoother on and Inits it (CGFXMainFrame 0xBA5A50). eax: Init's
    // (void).
    void EnableSmoothing(DWORD dwWindow, DWORD dwMaxCarry);

public:
    DWORD               m_dwFpsTime;        // +04 time of the last frames-per-second sample
    int                 m_nFps;             // +08 frames counted in the last full second
    int                 m_nFrameCount;      // +0C frames since m_dwFpsTime
    DWORD               m_dwTime;           // +10 the clock (ms)
    DWORD               m_dwFrameInterval;  // +14 1000 / m_nFrameRate, 0 = no limit
    UINT                m_nFrameRate;       // +18 frame limit (frames per second)
    int                 m_nTotalFrames;     // +1C frames since Reset
    DWORD               m_dwUnused;         // +20 zeroed by the ctor, not used by this obj
    DWORD               m_dwTotalTime;      // +24 sum of the elapsed times since Reset (ms)
    int                 m_nSkippedFrames;   // +28 frame intervals passed in the last Update
    int                 m_nElapsedTime;     // +2C elapsed time of the last frame (ms)
    float               m_fElapsedTime;     // +30 the same in seconds
    float               m_fTotalTime;       // +34 sum of m_fElapsedTime since Reset
    float               m_fSpeed;           // +38 time scale (1.0)
    BOOL                m_bSmoothing;       // +3C m_Smoother in use
    SFrameTimeSmoother  m_Smoother;         // +40
};

C_ASSERT(FIELD_OFFSET(CETime, m_Smoother) == 0x40);
C_ASSERT(sizeof(CETime) == 0x64);
