#pragma once

#include <windows.h>

// SSentOpcode: one entry of the sent-message history of Game.cpp (the list at 0x00EECD78 keeps the
// last 500; SendNetMessageNow 0x841590 appends). No RTTI; name ours.
struct SSentOpcode
{
    WORD wOpcode;      // +0x00 the message's opcode
    WORD wTime;        // +0x02 g_dwFrameTime / 100 when it was sent
};
C_ASSERT(sizeof(SSentOpcode) == 4);
