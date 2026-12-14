#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SChatMessage: one chat line the client sends (CGInterface::SendChatMessage 0x7907D0, request 0x7025)
// and keeps until the server answers: CGInterface's pending-chat map at +0x668 (LMap<BYTE, this>, node
// 80 bytes: key at node +0x0C, value at +0x10; isnil flag at +0x4D), keyed by the sequence number
// (QueueChatMessage 0x787C10). The lookup by sequence is 0x787DB0. No RTTI; the name is ours.
struct SChatMessage
{
    // 0x541630: no sequence yet (0xFF), chat type 0, both texts empty.
    SChatMessage() : bySequence(0xFF), byChatType(0) {}
    // 0x53E980: the destructor (the two strings).

    BYTE     bySequence;    // +0x00 the sequence number the server echoes back
    BYTE     byChatType;    // +0x01 1 all, 2 whisper, 3 GM, 4 party, 5 guild, 6 global, 11 union, ...
    BYTE     abyPad02[2];   // +0x02
    LWString strReceiver;   // +0x04 the whisper partner (type 2)
    LWString strMessage;    // +0x20 the text (at most 100 characters)
};
C_ASSERT(sizeof(SChatMessage) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(SChatMessage, strReceiver) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SChatMessage, strMessage) == (sizeof(void*) == 8 ? 40 : 0x20));
