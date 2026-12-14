#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

// SGInterfaceTextRowA: the element of CGInterface's three lists at +0x458 / +0x464 / +0x470 (list
// node 52 bytes: the clear 0x781380 frees the narrow string at element +0x04 and then the node).
// The rows of a job's active ranking (window 64): the answer 0xB0E4 (CNetProcessIn::OnJobRanking,
// list kind 0) fills them in the message's order.
struct SGInterfaceTextRowA
{
    BYTE    byRank;         // +0x00
    BYTE    abyPad01[3];
    LString strText;        // +0x04 the character name
    BYTE    by20;           // +0x20
    BYTE    abyPad21[3];
    DWORD   dw24;           // +0x24
    BYTE    by28;           // +0x28
    BYTE    abyPad29[3];
};
C_ASSERT(sizeof(SGInterfaceTextRowA) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(SGInterfaceTextRowA, strText) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SGInterfaceTextRowA, by20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SGInterfaceTextRowA, dw24) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(offsetof(SGInterfaceTextRowA, by28) == (sizeof(void*) == 8 ? 48 : 0x28));
