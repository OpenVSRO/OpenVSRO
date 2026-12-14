#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SConsoleTimedCommand: one queued line of a console command file ("CF" / "Zoe2"): the timer-100
// interval in milliseconds before it runs and the input line itself. Heap blocks (operator new(0x20),
// freed with free) held by pointer in CIFConsole::m_dequeTimedCommands; CIFConsole::OnTimer runs and
// frees the front one. No RTTI; the name is ours.
struct SConsoleTimedCommand
{
    DWORD    dwDelayMs;     // +0x00
    LWString strLine;       // +0x04
};
C_ASSERT(sizeof(SConsoleTimedCommand) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SConsoleTimedCommand, strLine) == (sizeof(void*) == 8 ? 8 : 0x04));
