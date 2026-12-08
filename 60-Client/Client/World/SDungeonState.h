#pragma once

#include <windows.h>    // BYTE, C_ASSERT
#include <stddef.h>     // offsetof

// SDungeonState (3 bytes, alignment 1): the three bytes of CICPlayer at +0x20FC that the packet
// handler 0x88B200 (OnPacketB045) sets together (CICPlayer::SetDungeonState 0x9D4E20) and the dead
// getter 0x6F72B0 copies as a word + a byte. Their meaning is not recovered.
struct SDungeonState
{
    BYTE byUnknown0;    // +0x00
    BYTE byUnknown1;    // +0x01
    BYTE byUnknown2;    // +0x02
};
C_ASSERT(offsetof(SDungeonState, byUnknown2) == 0x02);
C_ASSERT(sizeof(SDungeonState) == 0x03);
