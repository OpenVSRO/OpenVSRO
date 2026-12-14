#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

// SGInterfaceTextRowB: the element of CGInterface's three lists at +0x47C / +0x488 / +0x494 (list
// node 48 bytes: the clear 0x7813E0 frees the narrow string at element +0x04 and then the node).
// The rows of a job's contribution ranking (window 65): the answer 0xB0E4 (CNetProcessIn::
// OnJobRanking, list kind 1) fills them in the message's order.
struct SGInterfaceTextRowB
{
    BYTE    byRank;         // +0x00
    BYTE    abyPad01[3];
    LString strText;        // +0x04 the character name
    BYTE    by20;           // +0x20
    BYTE    abyPad21[3];
    DWORD   dw24;           // +0x24
};
C_ASSERT(sizeof(SGInterfaceTextRowB) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SGInterfaceTextRowB, strText) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SGInterfaceTextRowB, by20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SGInterfaceTextRowB, dw24) == (sizeof(void*) == 8 ? 44 : 0x24));
