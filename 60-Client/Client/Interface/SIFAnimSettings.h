#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIFAnimSettings: the sprite-sheet animation settings of a CIFWnd (+0x340, 28 bytes). SetAnimationFrames
// copies the whole block from the caller (memcpy 0x1C) and GetAnimationSettings returns its address.
// The frames are cut from a sheet of byColumns columns; frame i sits at column i % byColumns, row
// i / byColumns. The animation runs on CObjChild timers 1 (next frame), 2 (restart) and 3 (finish a
// partial frame).
struct SIFAnimSettings
{
    BOOL  bRestart;            // +0x00 after the last frame, restart (timer 2) after dwRestartDelay
    BOOL  bDelayInCycle;       // +0x04 SeekAnimationTime: the cycle length includes dwRestartDelay
    BYTE  byFrameCount;        // +0x08 number of frames (must equal the frame vector size to advance)
    BYTE  byCurFrame;          // +0x09 next frame to show
    BYTE  byColumns;           // +0x0A sheet columns (SetAnimationFrames)
    BYTE  byPad0B;             // +0x0B (no proven access; zeroed with +0x08 by the constructor)
    DWORD dwFrameTime;         // +0x0C milliseconds per frame
    DWORD dwRestartDelay;      // +0x10 milliseconds before a restart
    DWORD dwSheetWidth;        // +0x14 SetAnimationFrames: u extent of a frame = frame width / this
    DWORD dwSheetHeight;       // +0x18 v extent of a frame = frame height / this
};

C_ASSERT(sizeof(SIFAnimSettings) == 0x1C);
C_ASSERT(offsetof(SIFAnimSettings, byFrameCount)   == 0x08);
C_ASSERT(offsetof(SIFAnimSettings, byColumns)      == 0x0A);
C_ASSERT(offsetof(SIFAnimSettings, dwFrameTime)    == 0x0C);
C_ASSERT(offsetof(SIFAnimSettings, dwRestartDelay) == 0x10);
C_ASSERT(offsetof(SIFAnimSettings, dwSheetWidth)   == 0x14);
C_ASSERT(offsetof(SIFAnimSettings, dwSheetHeight)  == 0x18);
