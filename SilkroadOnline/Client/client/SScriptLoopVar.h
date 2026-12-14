#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LWString

// SScriptLoopVar: one loop variable of a CGScript "SS_LOOP" block (no RTTI, name ours). The header line
// `SS_LOOP <from> <to> <step> <name>` (ParseLoopHeader 0x52C730) declares it; ExpandLoop (0x520E70) runs
// nCur from nFrom up to (not including) nTo, and ExpandLoopBody (0x5205E0) writes nCur * nStep in place of
// every <name> of the body lines (and adds it in "#loop(<n>,<name>)"). sizeof 0x30.
struct SScriptLoopVar
{
    // 0x50E550
    SScriptLoopVar() : nFrom(0), nTo(0), nCur(0), nStep(0), nNameLength(0) {}

    int      nFrom;          // +0x00
    int      nTo;            // +0x04
    int      nCur;           // +0x08 the running value
    int      nStep;          // +0x0C the factor of the written value
    LWString strName;        // +0x10
    int      nNameLength;    // +0x2C strName's length
};

C_ASSERT(offsetof(SScriptLoopVar, strName)     == 0x10);
C_ASSERT(offsetof(SScriptLoopVar, nNameLength) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(sizeof(SScriptLoopVar) == (sizeof(void*) == 8 ? 56 : 0x30));
