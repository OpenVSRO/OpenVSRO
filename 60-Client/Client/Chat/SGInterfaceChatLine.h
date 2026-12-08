#pragma once

#include <windows.h>

// SGInterfaceChatLine: the element of CGInterface's chat history list at +0x69C (list node 40 bytes,
// cleared by 0x781440 without element destructors; AppendChatHistory 0x787F20 /
// PruneExpiredChatHistory 0x7880E0). Fields unnamed until those port.
struct SGInterfaceChatLine
{
    DWORD adw[8];           // +0x00 .. +0x1F
};
C_ASSERT(sizeof(SGInterfaceChatLine) == 0x20);
