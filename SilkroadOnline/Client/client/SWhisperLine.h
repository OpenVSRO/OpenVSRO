#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SWhisperLine (0x40, no RTTI; name ours): a whisper chat line split by CIFChatViewer::
// SeparateWhisperName ("$name message"): the target name and the message, with their lengths copied
// into the two leading counters. Constructor 0x7AA2F0 (both 0, both strings empty), copy constructor
// 0x7AA220, assignment 0x7AA650 (the counters, then both strings), destructor 0x7AA140 (the members'
// own).
struct SWhisperLine
{
    SWhisperLine() : nNameLength(0), nMessageLength(0) {}

    int      nNameLength;       // +0x00 strName.size() when it was split
    int      nMessageLength;    // +0x04 strMessage.size() when it was split
    LWString strName;           // +0x08
    LWString strMessage;        // +0x24
};
C_ASSERT(sizeof(SWhisperLine) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(offsetof(SWhisperLine, strName)    == 0x08);
C_ASSERT(offsetof(SWhisperLine, strMessage) == (sizeof(void*) == 8 ? 40 : 0x24));
