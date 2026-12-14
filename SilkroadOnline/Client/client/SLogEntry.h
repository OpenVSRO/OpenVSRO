#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <string>     // std::string (the client's locked pooled allocator)

// SLogEntry: one line of the client's debug log (client.cpp). BSDebugOutput hands every formatted line
// (with its trailing newline) to the log callback EnqueueLogMessage, which keeps the last 1000 lines in
// the log queue; the crash filter writes them into the dump file. Plain new / delete (operator new 0x20,
// free after the inlined string destructor).
struct SLogEntry
{
    DWORD       dwTime;   // +0x00 g_dwFrameTime when the line was queued
    std::string strText;  // +0x04 the line, newline included
};

C_ASSERT(offsetof(SLogEntry, strText) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SLogEntry) == (sizeof(void*) == 8 ? 40 : 0x20));
