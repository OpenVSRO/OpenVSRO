#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector

// SGInterfaceAutoMatchQueue (no RTTI, name ours): the party-match auto-match queue at CGInterface
// +0x64C. CIFPartyMatchAuto::OnStartButton fills vecIds with the registrations that match the wanted
// settings and sets bActive; each refused join answer (NetProcessInInterface, packet 0xB06D) asks
// the next one. The constructor sits in GInterface.cpp (0x7897B0), the two members next to it
// (0x786E20 / 0x786E70, owner free in the index).
struct SGInterfaceAutoMatchQueue
{
    // 0x7897B0
    SGInterfaceAutoMatchQueue();

    // 0x786E20: stop: not active, back to the first id, the ids dropped.
    void Reset();
    // 0x786E70: while active, request to join the next queued registration (0x706D); past the last
    // one the queue stops. FALSE (and reset) when the queue is not active (any more).
    BOOL ProcessNext();

    DWORD bActive;                        // +0x00 1 while the auto match runs
    int   nNext;                          // +0x04 the index of the next id to ask
    LVector<DWORD>::Type vecIds;          // +0x08 the party registration ids to try, ten at most
};

C_ASSERT(sizeof(SGInterfaceAutoMatchQueue) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(SGInterfaceAutoMatchQueue, vecIds) == 0x08);
