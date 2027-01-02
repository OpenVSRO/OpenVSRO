#pragma once

// Phase 2 frame-time instrumentation for the dx11 backend.
//
// RecordPresent() runs once per Present() call: the QPC interval between
// consecutive presents (the full frame period, including the previous present's
// wait) goes into a ring buffer of the most recent samples. When the environment
// variable OPENVSRO_DX11_FRAME_LOG is set, a per-frame CSV is written
// (frame,t_ms,frame_ms) plus a "# window ..." summary line every 300 frames.
// OPENVSRO_DX11_FRAME_LOG=1 uses dx11_frame_times.csv in the working directory;
// any other value is the output path. Unset, empty or "0" disables the log.
// The ring buffer records either way; the summary lines are computed from it.

#include <windows.h>
#include <stdio.h>

class CD3D11FrameStats
{
public:
    CD3D11FrameStats();
    ~CD3D11FrameStats();

    void Initialize();
    void Shutdown();
    void RecordPresent();

private:
    void WriteSummary();

    static const UINT kHistorySize = 2048;
    LARGE_INTEGER m_frequency;
    LARGE_INTEGER m_last;
    LARGE_INTEGER m_start;
    FILE* m_log;
    bool m_hasLast;
    float m_history[kHistorySize];
    UINT m_historyPos;
    UINT m_historyCount;
    unsigned long long m_frameIndex;
};
