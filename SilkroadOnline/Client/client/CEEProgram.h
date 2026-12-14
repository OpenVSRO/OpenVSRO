#pragma once

#include "BSLib/PoolStl.h"
#include "CEESourceList.h"

struct IEECommand;

// CEEProgram (RTTI .?AVCEEProgram@@, base CEESourceList, vftable 0xE0F534, 3 slots; sizeof 0x28). A
// source list with a command list per frame of the effect: every source adds a command to each frame
// of its range, numbered within the source.
class CEEProgram : public CEESourceList
{
public:
    // 0xCC3700
    explicit CEEProgram(CEEGlobalData* pGlobalData);

    // 0xCA8960 (the scalar deleting destructor 0xCA8EC0 is compiler-generated)
    virtual ~CEEProgram();

    // 0xCA9070 (vslot 2): rebuild the per-frame command lists.
    virtual void RebuildCommands();

public:
    LVector<LList<IEECommand*>::Type>::Type m_frameCommands;   // +0x18 released with free()
};

C_ASSERT(offsetof(CEEProgram, m_frameCommands) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CEEProgram) == (sizeof(void*) == 8 ? 64 : 0x28));
