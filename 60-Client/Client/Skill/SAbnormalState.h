#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SAbnormalState (0x10, no RTTI; name ours): one abnormal-state record of a character. CICharactor
// keeps them twice: by state bit in an LMap<DWORD, SAbnormalState> (+0x2C8; FindAbnormalState
// 0x9CF9A0, GetOrInsert 0x9D1B70) and as 32 fixed slots, one per bit, in an LVector<SAbnormalState>
// (+0x2D4; ReadAbnormalStates 0x9D2220 builds the 32 slots zeroed and walks them 16 bytes apart).
// ReadAbnormalStates writes byLevel from the packet and zeroes the rest; the other fields are set
// by the effect paths (CICharactor part B names them).
struct SAbnormalState
{
    BYTE  byFlag00;     // +0x00 0 when created
    BYTE  byPad01;      // +0x01
    WORD  wValue02;     // +0x02 0 when created
    BYTE  byLevel;      // +0x04 level read from the spawn / state packet
    BYTE  abyPad05[3];  // +0x05
    DWORD dwValue08;    // +0x08 0 when created
    DWORD dwValue0C;    // +0x0C 0 when created
};

C_ASSERT(sizeof(SAbnormalState) == 0x10);
C_ASSERT(offsetof(SAbnormalState, byLevel) == 0x04);
C_ASSERT(offsetof(SAbnormalState, dwValue0C) == 0x0C);
