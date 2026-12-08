#pragma once

// IRMAnimation.h: SIRMAnimation, the frame animation settings of an interface resource entry
// (SIRMResource::m_pAnimation). Names: the keys the loader CIRMManager 0x82C1D0 reads.

#include <windows.h>

// size 0x1C (operator new(0x1C) in 0x82C1D0, which zeroes +00, +04 and +08 before it reads the keys).
struct SIRMAnimation
{
    // Inlined in 0x82C1D0.
    SIRMAnimation()
        : m_bEnableLoop(FALSE), m_bEnableStopTimer(FALSE), m_byFrameCount(0)
    {
    }

    BOOL    m_bEnableLoop;          // +00 "EnableLoop"
    BOOL    m_bEnableStopTimer;     // +04 "EnableStopTimer"
    BYTE    m_byFrameCount;         // +08 "FrameCount"
    BYTE    m_byFrameIndex;         // +09 "FrameIndex"
    BYTE    m_byWidthCount;         // +0A "WidthCount"
    BYTE    m_byHeightCount;        // +0B "HeightCount"
    DWORD   m_dwSpeed;              // +0C "Speed"
    DWORD   m_dwStopTime;           // +10 "StopTime"
    DWORD   m_dwImageWidth;         // +14 "ImageWidth"
    DWORD   m_dwImageHeight;        // +18 "ImageHeight"
};

C_ASSERT(sizeof(SIRMAnimation) == 0x1C);
