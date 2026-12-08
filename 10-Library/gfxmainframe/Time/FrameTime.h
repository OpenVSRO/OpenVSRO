#pragma once

// FrameTime.h: the frame time globals of gfxmainframe (.bss 0x110F7F0..0x110F803). The frame
// update of CGFXMainFrame (CGFXMainFrame::ProcessFrame 0xBA4020) sets them once per frame from its
// update clock; game code reads them (CItemReuseDelayManager::Update, CEntityManager 0xBA34E0, ~30
// interface / object functions). No symbol names survive: names ours; the defining file is ours too
// (FrameTime.cpp).

#include <windows.h>

extern DWORD g_dwFrameTick;         // 0x110F7F0 timer ms / 50
extern int   g_nFrameTickDelta;     // 0x110F7F4 ticks since the last frame (at most 60)
extern DWORD g_dwElapsedTime;       // 0x110F7F8 ms since the last frame (at most 3000)
extern float g_fElapsedTime;        // 0x110F7FC seconds since the last frame (at most 3.0)
extern DWORD g_dwFrameTime;         // 0x110F800 timer ms of this frame

// 0xBA9AF0: start g_dwFrameTime at the current timeGetTime (WinMain, before the first log line, so the
// log entries carry a time before the first frame). Returns the time.
DWORD InitFrameTime();
