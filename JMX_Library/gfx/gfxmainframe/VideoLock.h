#pragma once

// VideoLock.h: SVideoLock, the description of a locked frame buffer that the 2D video classes fill
// (CLDibMem::Lock from its DIB section; the DirectDraw path of CLDDRAW from the locked surface) and
// that CLBaseVideo keeps at +0x804. No name in the binary (names ours). Its constructor is inline
// (out-of-line copy 0xBAD3D0, no caller; inlined in the CLBaseVideo constructor: the flag first),
// Clear as well (two out-of-line copies 0xBABE40 / 0xBABE60, no caller; inlined in CLDibMem::Lock
// and Unlock).

#include <windows.h>

struct SVideoLock
{
    // 0xBAD3D0
    SVideoLock()
    {
        bLocked = FALSE;
        nPitch = 0;
        nWidth = 0;
        nHeight = 0;
        pBits = NULL;
        hDC = NULL;
    }
    // 0xBABE40 / 0xBABE60: everything but the flag cleared; eax 0.
    int Clear()
    {
        nPitch = 0;
        nWidth = 0;
        nHeight = 0;
        pBits = NULL;
        hDC = NULL;
        return 0;
    }

    int     nPitch;     // +00 bytes per row
    int     nWidth;     // +04
    int     nHeight;    // +08
    void*   pBits;      // +0C
    HDC     hDC;        // +10 the memory DC (DIB path only)
    BOOL    bLocked;    // +14
};

C_ASSERT(sizeof(SVideoLock) == (sizeof(void*) == 8 ? 40 : 0x18));
