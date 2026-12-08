#include "FrameTime.h"
#include <mmsystem.h>   // timeGetTime

// Zero-initialised in the binary (.bss).
DWORD g_dwFrameTick;
int   g_nFrameTickDelta;
DWORD g_dwElapsedTime;
float g_fElapsedTime;
DWORD g_dwFrameTime;

// 0xBA9AF0
DWORD InitFrameTime()
{
    g_dwFrameTime = timeGetTime();
    return g_dwFrameTime;
}
