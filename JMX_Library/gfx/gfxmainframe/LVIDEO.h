#pragma once

// LVIDEO.h: CLVIDEO (RTTI .?AVCLVIDEO@@, base CLDDRAW, vftable 0xE094DC: the scalar deleting
// destructor only; 0x1828 bytes), the 2D video object CGFXMainFrame draws through (lock the frame
// buffer, read it, unlock, present). Code in the ETime.cpp obj range (0xBAB4E0..0xBABE20); file named
// after the class. Method names ours apart from the message strings ("GetMemoryPtr", "lock2",
// "Unlock2").
// The client's only object is g_LVideo (0x110FBC0). Init 0xBABAB0 (mode, DIBs, DirectDraw) is never
// called, nor the other functions around it (0xBAB400..0xBAB440 accessors, 0xBAB550 fonts, 0xBAB590
// colour keys, the rectangle helpers 0xBAB730..0xBAB990, 0xBABE80, 0xBABE90 / 0xBABF90 colour
// match): not ported. So m_bInit stays false and Lock / Unlock / GetMemoryPtr return 0, Present
// does nothing.

#include "gfx/gfxmainframe/LDDRAW.h"

class CLVIDEO : public CLDDRAW
{
public:
    // 0xBAB4E0
    CLVIDEO();
    // 0xBABA40 (scalar deleting 0xBABE20): Close.
    virtual ~CLVIDEO();                                                         // 0

    // 0xBAB5D0: releases the text DIB and the frame buffer of the current mode (the DirectDraw
    // objects or the window DIB); eax 0.
    int Close();
    // 0xBAB620: m_Lock's flag.
    BOOL IsLocked();
    // 0xBAB690: &m_Lock while locked, else NULL (a message box first when not locked).
    SVideoLock* GetMemoryPtr();
    // 0xBAB6D0: the frame to the screen (Flip, or the window DIB drawn to the window DC).
    void Present();
    // 0xBABD60: locks the frame buffer of the current mode into m_Lock; locking twice shows a message
    // box and writes to address 0 (a deliberate crash).
    BOOL Lock();
    // 0xBABDC0: unlocks m_Lock (a message box first when not locked).
    BOOL Unlock();

public:
    CLDibMem    m_TextDib;          // +17FC the 1000 x 64 text DIB of Init
};

C_ASSERT(sizeof(CLVIDEO) == (sizeof(void*) == 8 ? 6344 : 0x1828));

// 0x110FBC0 (dynamic initializer 0xD78FE0, atexit destructor 0xD7E550); name ours.
extern CLVIDEO g_LVideo;
